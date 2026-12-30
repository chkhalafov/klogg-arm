#!/bin/sh
# Builds klogg for this kind of Mac (Apple Silicon or Intel) and packs it into a dmg
# which can be given to others. Needs: brew install cmake ninja boost ragel
#
# Usage: packaging/osx/make_dmg.sh
#
# Qt comes from qt.io, because the one of Homebrew only runs on the macOS version
# of the Mac where it was installed.

set -eu

qt_series=6.10
target=14.0

root=$(cd "$(dirname "$0")/../.." && pwd)
build=$root/build_dmg
arch=$(uname -m)
version=$(sed -n 's/.*KLOGG_VERSION=\([0-9]*\.[0-9]*\.[0-9]*\).*/\1/p' \
    "$root/.github/actions/klogg-version/action.yml")
app=$build/output/klogg.app
dmg=$build/klogg-$version-mac-$arch.dmg

# Other programs named cc or c++ can come first in PATH
export CC=/usr/bin/cc CXX=/usr/bin/c++

mkdir -p "$build"
if [ ! -x "$build/tools/bin/aqt" ]; then
    /usr/bin/python3 -m venv "$build/tools"
    "$build/tools/bin/pip" install --quiet aqtinstall
fi
qt_version=$("$build/tools/bin/aqt" list-qt mac desktop --spec "$qt_series" --latest-version)
qt=$build/qt/$qt_version/macos
if [ ! -x "$qt/bin/macdeployqt" ]; then
    echo "Downloading Qt $qt_version"
    "$build/tools/bin/aqt" install-qt mac desktop "$qt_version" clang_64 \
        --modules qt5compat --outputdir "$build/qt"
fi

cmake -G Ninja -S "$root" -B "$build" -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DCMAKE_PREFIX_PATH="$qt" -DCMAKE_OSX_ARCHITECTURES="$arch" \
    -DKLOGG_OSX_DEPLOYMENT_TARGET="$target" -DKLOGG_GENERIC_CPU=ON \
    -DKLOGG_OVERRIDE_MALLOC=OFF
# A bundle from an earlier run is signed and changed already
rm -rf "${build:?}/output/klogg.app"
cmake --build "$build" -t ci_build
(cd "$build" && ctest -R klogg_smoke --output-on-failure)

"$qt/bin/macdeployqt" "$app" -always-overwrite
# Apple Silicon refuses to run code without a signature. This one has no name, so
# others have to allow klogg once in the system settings.
codesign --force --deep --sign - "$app"
"$root/packaging/osx/verify_bundle.sh" "$app" "$arch"

foreign=$(find "$app" -type f -perm -u+x -exec otool -L {} + 2>/dev/null \
    | grep -E '^[[:space:]]+(/opt/homebrew|/usr/local|/Users)/' || true)
if [ -n "$foreign" ]; then
    echo "These libraries are not on other Macs:"
    echo "$foreign"
    exit 1
fi

staging=$(mktemp -d)
ditto "$app" "$staging/klogg.app"
ln -s /Applications "$staging/Applications"
hdiutil create -volname klogg -srcfolder "$staging" -format UDZO -ov "$dmg"
rm -rf "${staging:?}"

echo
echo "Done: $dmg"
echo "Runs on macOS $target or newer, $arch"
