# Copyright (c) 2026 Analog Devices, Inc.
# SPDX-License-Identifier: BSD-3-Clause

message(STATUS "Maxim Platform")

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

# Pass TARGET to the try_compile() projects of CMake, as capi-stm32 does.
# TARGET must have the same value there as in the main build. Otherwise the
# compiler flags below are not set.
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES TARGET)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}")

# Find the MSDK (Maxim Microcontrollers SDK). MSDK is a static tree of driver
# sources, with an optional cross-compiler and OpenOCD. It has no code
# generation step (see sdk/maxim_platform_sdk.cmake).
if(NOT MAXIM_SDK_PATH)
    if(DEFINED ENV{MAXIM_SDK_PATH})
        set(MAXIM_SDK_PATH "$ENV{MAXIM_SDK_PATH}")
    endif()
endif()
if(NOT MAXIM_SDK_PATH OR NOT IS_DIRECTORY "${MAXIM_SDK_PATH}")
    message(FATAL_ERROR
        "MAXIM_SDK_PATH not set or not a directory (got '${MAXIM_SDK_PATH}'). "
        "Export MAXIM_SDK_PATH=/path/to/MaximSDK or pass -DMAXIM_SDK_PATH=...")
endif()
set(MAXIM_LIBRARIES "${MAXIM_SDK_PATH}/Libraries")
if(NOT IS_DIRECTORY "${MAXIM_LIBRARIES}")
    message(FATAL_ERROR "MAXIM_SDK_PATH (${MAXIM_SDK_PATH}) has no Libraries/ subdirectory -- is this a valid MaximSDK install?")
endif()

# The tool locations depend on the install type. A standalone MSDK has them in
# <sdk>/Tools. CodeFusion Studio has them in <cfs>/Tools, two levels above the
# directory that MAXIM_SDK_PATH names. Collect both roots. -DMAXIM_TOOLS_PATH
# or the environment variable of the same name replaces them. Each search
# below uses the first root that has the tool.
if(NOT MAXIM_TOOLS_PATH AND DEFINED ENV{MAXIM_TOOLS_PATH})
    set(MAXIM_TOOLS_PATH "$ENV{MAXIM_TOOLS_PATH}")
endif()
if(MAXIM_TOOLS_PATH)
    set(MAXIM_TOOLS_ROOTS "${MAXIM_TOOLS_PATH}")
else()
    get_filename_component(_maxim_cfs_root "${MAXIM_SDK_PATH}/../.." ABSOLUTE)
    set(MAXIM_TOOLS_ROOTS "${MAXIM_SDK_PATH}/Tools" "${_maxim_cfs_root}/Tools")
    unset(_maxim_cfs_root)
endif()

if(USE_VENDOR_TOOLCHAIN)
    # GNUTools/<version>/bin is the MSDK layout. gcc/<triple>/bin and gcc/bin
    # are the CodeFusion Studio layout. The glob works for any version. The
    # arm-none-eabi-gcc check drops directories with another toolchain.
    set(_maxim_gcc_globs "")
    foreach(_maxim_tools_root IN LISTS MAXIM_TOOLS_ROOTS)
        list(APPEND _maxim_gcc_globs
            "${_maxim_tools_root}/GNUTools/*/bin"
            "${_maxim_tools_root}/gcc/*/bin"
            "${_maxim_tools_root}/gcc/bin")
    endforeach()
    file(GLOB _maxim_gcc_bin ${_maxim_gcc_globs})

    foreach(_maxim_bin IN LISTS _maxim_gcc_bin)
        if(EXISTS "${_maxim_bin}/arm-none-eabi-gcc")
            set(CROSS_COMPILER_BIN "${_maxim_bin}")
            break()
        endif()
    endforeach()

    if(CROSS_COMPILER_BIN)
        message(STATUS "Using vendor-bundled GCC: ${CROSS_COMPILER_BIN}")
    else()
        string(REPLACE ";" "\n  " _maxim_tools_roots_pretty "${MAXIM_TOOLS_ROOTS}")
        message(FATAL_ERROR
            "USE_VENDOR_TOOLCHAIN=ON but could not locate a vendor-bundled "
            "arm-none-eabi-gcc under any of:\n  ${_maxim_tools_roots_pretty}\n"
            "-- refusing to silently fall back to "
            "whatever arm-none-eabi-gcc happens to be on PATH, which may not match "
            "the toolchain this platform was verified against. Fix MAXIM_SDK_PATH, "
            "point -DMAXIM_TOOLS_PATH=... at the directory holding GNUTools/ or gcc/, "
            "or configure with -DUSE_VENDOR_TOOLCHAIN=OFF to use PATH deliberately.")
    endif()

    find_program(CMAKE_C_COMPILER   arm-none-eabi-gcc  HINTS ${CROSS_COMPILER_BIN})
    find_program(CMAKE_CXX_COMPILER arm-none-eabi-g++  HINTS ${CROSS_COMPILER_BIN})
    find_program(CMAKE_ASM_COMPILER arm-none-eabi-gcc  HINTS ${CROSS_COMPILER_BIN})
    find_program(CMAKE_LINKER       arm-none-eabi-ld   HINTS ${CROSS_COMPILER_BIN})
    find_program(CMAKE_SIZE         arm-none-eabi-size HINTS ${CROSS_COMPILER_BIN})
    find_program(CMAKE_OBJCOPY      arm-none-eabi-objcopy HINTS ${CROSS_COMPILER_BIN})

    if(NOT CMAKE_C_COMPILER)
        message(FATAL_ERROR
            "arm-none-eabi-gcc not found (searched CROSS_COMPILER_BIN=${CROSS_COMPILER_BIN} and PATH). "
            "Install the ARM GCC toolchain or the MaximSDK. "
            "To use a compiler already on PATH instead, configure with -DUSE_VENDOR_TOOLCHAIN=OFF.")
    endif()
else()
    set(CMAKE_C_COMPILER arm-none-eabi-gcc)
    set(CMAKE_CXX_COMPILER arm-none-eabi-g++)
    set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)
    set(CMAKE_LINKER arm-none-eabi-ld)
    set(CMAKE_SIZE arm-none-eabi-size)
    set(CMAKE_OBJCOPY arm-none-eabi-objcopy)
endif()

# Find OpenOCD. Order: -DOPENOCD_PATH, the tools directories, then the system.
if(NOT OPENOCD_PATH)
    foreach(_maxim_tools_root IN LISTS MAXIM_TOOLS_ROOTS)
        foreach(_maxim_ocd_dir "${_maxim_tools_root}/OpenOCD" "${_maxim_tools_root}/openocd")
            foreach(_maxim_ocd_exe "${_maxim_ocd_dir}/openocd" "${_maxim_ocd_dir}/bin/openocd")
                if(NOT OPENOCD_PATH AND EXISTS "${_maxim_ocd_exe}")
                    set(OPENOCD_PATH "${_maxim_ocd_exe}")
                endif()
            endforeach()
        endforeach()
    endforeach()
    if(OPENOCD_PATH)
        message(STATUS "Using vendor-bundled OpenOCD: ${OPENOCD_PATH}")
    endif()
endif()
if(NOT OPENOCD_PATH)
    find_program(OPENOCD_PATH NAMES openocd DOC "Path to OpenOCD executable")
    if(OPENOCD_PATH)
        message(STATUS "Found system OpenOCD: ${OPENOCD_PATH}")
    else()
        message(STATUS "OpenOCD not found")
    endif()
endif()
foreach(_maxim_tools_root IN LISTS MAXIM_TOOLS_ROOTS)
    foreach(_maxim_ocd_dir "${_maxim_tools_root}/OpenOCD" "${_maxim_tools_root}/openocd")
        foreach(_maxim_ocd_scripts "${_maxim_ocd_dir}/scripts" "${_maxim_ocd_dir}/share/openocd/scripts")
            if(NOT OPENOCD_SCRIPTS AND EXISTS "${_maxim_ocd_scripts}")
                set(OPENOCD_SCRIPTS "${_maxim_ocd_scripts}")
            endif()
        endforeach()
    endforeach()
endforeach()

set(CMAKE_EXECUTABLE_SUFFIX_ASM ".elf")
set(CMAKE_EXECUTABLE_SUFFIX_C ".elf")
set(CMAKE_EXECUTABLE_SUFFIX_CXX ".elf")

# Get the CPU flags from the chip descriptor (sdk/chips/<chip>.cmake).
# A new chip needs no change here.
include("${CMAKE_CURRENT_LIST_DIR}/../sdk/maxim_chip_table.cmake")
set(MAXIM_MCU_FLAGS "${MAXIM_CHIP_CPU_FLAGS}")
message(STATUS "Detected Maxim MCU: ${TARGET} (${MAXIM_CHIP_CPU_FLAGS})")

set(CMAKE_C_FLAGS "${MAXIM_MCU_FLAGS} -ffunction-sections -fdata-sections" CACHE STRING "C compiler flags" FORCE)
set(CMAKE_CXX_FLAGS "${MAXIM_MCU_FLAGS} -ffunction-sections -fdata-sections" CACHE STRING "C++ compiler flags" FORCE)
set(CMAKE_ASM_FLAGS "${MAXIM_MCU_FLAGS} -x assembler-with-cpp" CACHE STRING "ASM compiler flags" FORCE)

set(CMAKE_C_FLAGS_DEBUG "-g3 -Og -DDEBUG" CACHE STRING "C compiler flags for Debug" FORCE)
set(CMAKE_CXX_FLAGS_DEBUG "-g3 -Og -DDEBUG" CACHE STRING "C++ compiler flags for Debug" FORCE)
set(CMAKE_ASM_FLAGS_DEBUG "-g3" CACHE STRING "ASM compiler flags for Debug" FORCE)

set(CMAKE_C_FLAGS_RELEASE "-O2 -DNDEBUG" CACHE STRING "C compiler flags for Release" FORCE)
set(CMAKE_CXX_FLAGS_RELEASE "-O2 -DNDEBUG" CACHE STRING "C++ compiler flags for Release" FORCE)
set(CMAKE_ASM_FLAGS_RELEASE "" CACHE STRING "ASM compiler flags for Release" FORCE)

# Linker flags. maxim_platform_sdk.cmake adds the linker script, because it
# depends on MAXIM_LIBRARIES and TARGET.
set(CMAKE_EXE_LINKER_FLAGS "${MAXIM_MCU_FLAGS} -specs=nosys.specs -Wl,--gc-sections --entry=Reset_Handler -Wl,-Map=output.map" CACHE STRING "Linker flags for MCU" FORCE)

if(NOT PROBE)
    set(PROBE "openocd")
endif()
