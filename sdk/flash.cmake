# Copyright (c) 2026 Analog Devices, Inc.
# SPDX-License-Identifier: BSD-3-Clause

# capi-maxim flash and debug targets, for every supported Maxim chip.
#
# Provides: capi_maxim_add_flash_target(TARGET_NAME)
# It writes openocd.cfg and adds the flash, reset, erase, debug_server and
# debug targets.
#
# OpenOCD comes from toolchain.cmake (MSDK or CodeFusion Studio tools, or the
# system). The target config comes from MAXIM_CHIP_OPENOCD_TARGET in
# sdk/chips/<chip>.cmake. The interface config is CMSIS-DAP, which all the
# boards verified so far use. Set MAXIM_OPENOCD_INTERFACE for another probe.
#
# Save the directory at file scope, as maxim_platform_sdk.cmake does.
# CMAKE_CURRENT_LIST_DIR inside a function is the directory of the caller.
set(_maxim_flash_dir "${CMAKE_CURRENT_LIST_DIR}")

function(capi_maxim_add_flash_target TARGET_NAME)
    capi_maxim_post_build(${TARGET_NAME})
    if(NOT OPENOCD_PATH)
        message(WARNING "OpenOCD not found -- flash/debug targets unavailable.")
        return()
    endif()

    if(NOT DEFINED MAXIM_OPENOCD_INTERFACE)
        set(MAXIM_OPENOCD_INTERFACE "interface/cmsis-dap.cfg")
    endif()
    if(NOT DEFINED MAXIM_OPENOCD_TARGET)
        include("${_maxim_flash_dir}/maxim_chip_table.cmake")
        set(MAXIM_OPENOCD_TARGET "${MAXIM_CHIP_OPENOCD_TARGET}")
    endif()

    set(_ocd_cfg "${CMAKE_BINARY_DIR}/openocd.cfg")
    file(WRITE "${_ocd_cfg}"
"source [find ${MAXIM_OPENOCD_INTERFACE}]\n\
source [find ${MAXIM_OPENOCD_TARGET}]\n")

    set(_scripts_flag "")
    if(OPENOCD_SCRIPTS)
        set(_scripts_flag -s ${OPENOCD_SCRIPTS})
    endif()

    set(_elf "$<TARGET_FILE:${TARGET_NAME}>")

    add_custom_target(flash
        COMMAND "${OPENOCD_PATH}"
            ${_scripts_flag}
            -f ${_ocd_cfg}
            -c "program ${_elf} verify reset exit"
        DEPENDS ${TARGET_NAME}
        COMMENT "Flashing ${TARGET_NAME} via OpenOCD..."
        VERBATIM
    )

    add_custom_target(reset
        COMMAND "${OPENOCD_PATH}"
            ${_scripts_flag}
            -f ${_ocd_cfg}
            -c "init" -c "reset run" -c "exit"
        COMMENT "Resetting board..."
        VERBATIM
    )

    add_custom_target(erase
        COMMAND "${OPENOCD_PATH}"
            ${_scripts_flag}
            -f ${_ocd_cfg}
            -c "init" -c "halt" -c "flash erase_sector 0 0 last" -c "exit"
        COMMENT "Erasing flash..."
        VERBATIM
    )

    add_custom_target(debug_server
        COMMAND "${OPENOCD_PATH}"
            ${_scripts_flag}
            -f ${_ocd_cfg}
        COMMENT "Starting OpenOCD debug server..."
        VERBATIM
    )

    find_program(_gdb NAMES arm-none-eabi-gdb gdb-multiarch)
    if(_gdb)
        set(_gdbinit "${CMAKE_BINARY_DIR}/gdbinit")
        file(WRITE "${_gdbinit}"
"target extended-remote :3333\n\
monitor reset halt\n\
load\n\
monitor reset init\n")

        add_custom_target(debug
            COMMAND ${_gdb}
                -x ${_gdbinit}
                ${_elf}
            DEPENDS ${TARGET_NAME}
            COMMENT "Launching GDB debug session..."
            VERBATIM
        )
    endif()

    message(STATUS "Flash targets: flash, reset, erase, debug_server (${OPENOCD_PATH})")
endfunction()

# Post-build step: write the .hex and .bin files and print the size
function(capi_maxim_post_build TARGET_NAME)
    find_program(_objcopy arm-none-eabi-objcopy)
    find_program(_size arm-none-eabi-size)

    if(_objcopy)
        add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
            COMMAND ${_objcopy} -O ihex $<TARGET_FILE:${TARGET_NAME}>
                    $<TARGET_FILE_DIR:${TARGET_NAME}>/$<TARGET_FILE_BASE_NAME:${TARGET_NAME}>.hex
            COMMAND ${_objcopy} -O binary $<TARGET_FILE:${TARGET_NAME}>
                    $<TARGET_FILE_DIR:${TARGET_NAME}>/$<TARGET_FILE_BASE_NAME:${TARGET_NAME}>.bin
            COMMENT "Generating .hex and .bin"
        )
    endif()

    if(_size)
        add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
            COMMAND ${_size} --format=berkeley $<TARGET_FILE:${TARGET_NAME}>
            COMMENT "Binary size:"
        )
    endif()
endfunction()
