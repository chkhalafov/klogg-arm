#!/bin/sh
# Checks that application bundle can run natively on given architecture:
# every executable and library has to contain code for it and signature must be valid.
#
# Usage: verify_bundle.sh <path to app bundle> <arm64|x86_64>

set -eu

bundle=$1
arch=$2

# The shell of macOS needs the opening brackets in "case" here
report=$(find "$bundle" -type f | while IFS= read -r file; do
    if archs=$(lipo -archs "$file" 2>/dev/null); then
        case " $archs " in
        (*" $arch "*) ;;
        (*) echo "$file: $archs" ;;
        esac
    fi
done)

if [ -n "$report" ]; then
    echo "Binaries without $arch code:"
    echo "$report"
    exit 1
fi

if ! lipo -archs "$bundle/Contents/MacOS/klogg"; then
    echo "No klogg executable in $bundle"
    exit 1
fi

codesign --verify --deep --strict --verbose=2 "$bundle"
