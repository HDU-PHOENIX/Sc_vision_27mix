# Cross-compile toolchain for AX650 (aarch64).
#
# Required environment variables:
#   AX650_TOOLCHAIN_ROOT  directory containing bin/aarch64-none-linux-gnu-g++
#   AX650_SYSROOT         target sysroot copied from the board
#
# Usage:
#   export AX650_TOOLCHAIN_ROOT=$HOME/toolchains/gcc-arm-9.2-...
#   export AX650_SYSROOT=$HOME/ax650-sysroot
#   cmake -B build_ax650_cross -DCMAKE_TOOLCHAIN_FILE=cmake/aarch64-toolchain.cmake ...

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

if(NOT DEFINED ENV{AX650_TOOLCHAIN_ROOT})
  message(FATAL_ERROR "AX650_TOOLCHAIN_ROOT is not set")
endif()
if(NOT DEFINED ENV{AX650_SYSROOT})
  message(FATAL_ERROR "AX650_SYSROOT is not set")
endif()

set(AX650_TOOLCHAIN_ROOT "$ENV{AX650_TOOLCHAIN_ROOT}")
set(AX650_SYSROOT "$ENV{AX650_SYSROOT}")

set(CMAKE_C_COMPILER "${AX650_TOOLCHAIN_ROOT}/bin/aarch64-none-linux-gnu-gcc")
set(CMAKE_CXX_COMPILER "${AX650_TOOLCHAIN_ROOT}/bin/aarch64-none-linux-gnu-g++")

set(CMAKE_SYSROOT "${AX650_SYSROOT}")
set(CMAKE_FIND_ROOT_PATH "${AX650_SYSROOT}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# GCC 9 needs the separate libstdc++fs for <filesystem>. GCC 10+ has it in
# libstdc++ already.
execute_process(
  COMMAND "${CMAKE_CXX_COMPILER}" -dumpversion
  OUTPUT_VARIABLE AX650_GCC_VERSION
  OUTPUT_STRIP_TRAILING_WHITESPACE
)
if(AX650_GCC_VERSION VERSION_LESS 10)
  set(CMAKE_EXE_LINKER_FLAGS_INIT "-lstdc++fs")
  set(CMAKE_SHARED_LINKER_FLAGS_INIT "-lstdc++fs")
endif()
