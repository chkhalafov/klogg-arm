# QString::arg in recent Qt versions does not accept QFlags.
# Runs in KArchive source directory after download, can be applied several times.
foreach(file kar.cpp karchive.cpp krcc.cpp)
  set(path "${CMAKE_CURRENT_SOURCE_DIR}/karchive/src/${file}")
  file(READ "${path}" content)
  string(REGEX REPLACE "\\.arg\\(((d->)?mode)\\)" ".arg(static_cast<int>(\\1))" content "${content}")
  file(WRITE "${path}" "${content}")
endforeach()
