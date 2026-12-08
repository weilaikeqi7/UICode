set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)

# 交叉编译器前缀：优先取 -DCROSS_COMPILE=...，其次环境变量 CROSS_COMPILE，默认 aarch64-v01c01-linux-gnu-
if(DEFINED CROSS_COMPILE AND NOT "${CROSS_COMPILE}" STREQUAL "")
    set(_CROSS_PREFIX "${CROSS_COMPILE}")
elseif(DEFINED ENV{CROSS_COMPILE} AND NOT "$ENV{CROSS_COMPILE}" STREQUAL "")
    set(_CROSS_PREFIX "$ENV{CROSS_COMPILE}")
else()
    set(_CROSS_PREFIX "aarch64-v01c01-linux-gnu-")
endif()

if(IS_ABSOLUTE "${_CROSS_PREFIX}" AND EXISTS "${_CROSS_PREFIX}gcc" AND EXISTS "${_CROSS_PREFIX}g++")
    set(CMAKE_C_COMPILER   "${_CROSS_PREFIX}gcc")
    set(CMAKE_CXX_COMPILER "${_CROSS_PREFIX}g++")
else()
    find_program(CMAKE_C_COMPILER
        NAMES "${_CROSS_PREFIX}gcc"
        HINTS /opt/toolchain/bin
        NO_CMAKE_FIND_ROOT_PATH
    )
    find_program(CMAKE_CXX_COMPILER
        NAMES "${_CROSS_PREFIX}g++"
        HINTS /opt/toolchain/bin
        NO_CMAKE_FIND_ROOT_PATH
    )
endif()

if(NOT CMAKE_C_COMPILER OR NOT CMAKE_CXX_COMPILER)
    message(FATAL_ERROR
        "Cannot find ${_CROSS_PREFIX}gcc/g++ in PATH or /opt/toolchain/bin. "
        "Ensure the toolchain bin directory is in PATH (or pass -DCROSS_COMPILE=<prefix>).")
endif()

# Cortex-A55 架构指令集（海思 Hi3519DV500 必选）
set(CMAKE_C_FLAGS_INIT   "-mcpu=cortex-a55")
set(CMAKE_CXX_FLAGS_INIT "-mcpu=cortex-a55")

set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
