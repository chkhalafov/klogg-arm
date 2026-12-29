include(CheckCXXCompilerFlag)

# On macOS the architecture klogg is built for can differ from the one of the build host,
# CMAKE_OSX_ARCHITECTURES takes precedence if it is set.
if(APPLE AND CMAKE_OSX_ARCHITECTURES)
  list(LENGTH CMAKE_OSX_ARCHITECTURES _klogg_arch_count)
  if(_klogg_arch_count GREATER 1)
    message(FATAL_ERROR "Universal binaries are not supported, SIMD code in dependencies is configured for a single "
                        "architecture. Build klogg for each architecture separately."
    )
  endif()
  set(KLOGG_TARGET_PROCESSOR "${CMAKE_OSX_ARCHITECTURES}")
else()
  set(KLOGG_TARGET_PROCESSOR "${CMAKE_SYSTEM_PROCESSOR}")
endif()

if(KLOGG_TARGET_PROCESSOR MATCHES "^(arm64|aarch64|ARM64)")
  set(KLOGG_TARGET_ARM64 TRUE)
else()
  set(KLOGG_TARGET_ARM64 FALSE)
endif()

# "native" flags describe the build host, so they can't be used when its architecture is different
if(APPLE AND NOT KLOGG_TARGET_PROCESSOR STREQUAL CMAKE_HOST_SYSTEM_PROCESSOR)
  set(KLOGG_CROSS_ARCH TRUE)
else()
  set(KLOGG_CROSS_ARCH FALSE)
endif()

message("Target processor ${KLOGG_TARGET_PROCESSOR}")

# Selects compiler flags for 64-bit ARM.
#
# Generic builds must run on any CPU of the platform. For macOS that is Apple M1,
# other systems use compiler defaults (armv8-a). Local builds are tuned for the build host.
function(klogg_get_arm64_flags result)
  set(flags "")

  if(APPLE)
    set(flags "-mcpu=apple-m1")
    if(NOT KLOGG_GENERIC_CPU AND NOT KLOGG_CROSS_ARCH)
      check_cxx_compiler_flag("-mcpu=native" KLOGG_HAS_MCPU_NATIVE)
      if(KLOGG_HAS_MCPU_NATIVE)
        set(flags "-mcpu=native")
      endif()
    endif()
  elseif(NOT KLOGG_GENERIC_CPU AND NOT CMAKE_CROSSCOMPILING)
    check_cxx_compiler_flag("-march=native" KLOGG_HAS_MARCH_NATIVE)
    if(KLOGG_HAS_MARCH_NATIVE)
      set(flags "-march=native")
    endif()
  endif()

  set(${result}
      "${flags}"
      PARENT_SCOPE
  )
endfunction()
