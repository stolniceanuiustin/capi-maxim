# Copyright (c) 2026 Analog Devices, Inc.
# SPDX-License-Identifier: BSD-3-Clause

# capi-maxim: CAPI platform backend for Maxim MCUs (all supported chips)
#
# Provides: the capi_maxim library target (add_subdirectory)
# Requires: CAPI_DIR (CAPI headers) and the CONFIG_* symbols from Kconfig

cmake_minimum_required(VERSION 3.27)

if(NOT DEFINED CAPI_DIR)
    message(FATAL_ERROR "CAPI_DIR is not set. Point it at the CAPI interface repo.")
endif()

# The Kconfig SoC choice and TARGET (from the preset) must agree. This check
# catches a board whose defconfig and preset TARGET do not match.
if(DEFINED TARGET)
    string(TOUPPER "${TARGET}" _maxim_target_upper)
    if(DEFINED CONFIG_MAXIM_${_maxim_target_upper} AND NOT CONFIG_MAXIM_${_maxim_target_upper})
        message(FATAL_ERROR
            "TARGET='${TARGET}' does not match the Kconfig MAXIM SoC choice "
            "(CONFIG_MAXIM_${_maxim_target_upper} is not set). Check this "
            "board's _defconfig against its CMakePresets.json TARGET.")
    endif()
endif()

# Add sources only if the feature toggle is set (capi-stm32 and capi-ftdi do the same)
function(capi_maxim_sources_ifdef feature_toggle source)
    if(${feature_toggle})
        target_sources(capi_maxim PRIVATE ${source} ${ARGN})
    endif()
endfunction()

# The MSDK die of the chip. MSDK has one <periph>_<die>.c per die. The MXC
# wrappers here use the same die name, so a wrapper matches its MSDK header.
# MSDK uses the ai85 variant of UART and GPIO for AI parts, but has no
# spi_ai85.c. SPI always uses the meNN name, so there are two die values.
#
# capi_maxim_config_sdk() in maxim_platform_sdk.cmake sets MAXIM_CHIP_ME_SUFFIX
# and MAXIM_CHIP_AI_VARIANT. capi_create_application() runs it before it
# calls add_subdirectory() for this file.
if(NOT MAXIM_CHIP_ME_SUFFIX)
    message(FATAL_ERROR
        "MAXIM_CHIP_ME_SUFFIX not set -- capi_maxim_config_sdk() must run "
        "before add_subdirectory(capi-maxim), and sdk/chips/${TARGET}.cmake "
        "must name this chip's MSDK die.")
endif()
set(_maxim_die "${MAXIM_CHIP_ME_SUFFIX}")
if(MAXIM_CHIP_AI_VARIANT)
    set(_maxim_die_ai "ai85")
else()
    set(_maxim_die_ai "${MAXIM_CHIP_ME_SUFFIX}")
endif()

# Stop with the chip name if the die has no MXC wrapper
function(capi_maxim_require_mxc_wrapper periph die out_var)
    set(_w "${CMAKE_CURRENT_SOURCE_DIR}/platform/${periph}/maxim_mxc_${periph}_${die}.c")
    if(NOT EXISTS "${_w}")
        message(FATAL_ERROR
            "TARGET '${TARGET}' is MSDK die '${die}', but no MXC ${periph} "
            "wrapper exists at ${_w}. Add one modelled on the other "
            "platform/${periph}/maxim_mxc_${periph}_*.c, matching what that "
            "chip's own ${periph}.h (or CMSIS gpio_regs.h) declares.")
    endif()
    set(${out_var} "${_w}" PARENT_SCOPE)
endfunction()

# Core sources, always built. They do not depend on the chip.
add_library(capi_maxim OBJECT
    ${CMAKE_CURRENT_SOURCE_DIR}/platform/maxim_capi_platform.c
    ${CMAKE_CURRENT_SOURCE_DIR}/platform/maxim_capi_irq.c
    ${CMAKE_CURRENT_SOURCE_DIR}/platform/maxim_capi_time.c
    ${CMAKE_CURRENT_SOURCE_DIR}/platform/maxim_capi_alloc.c
)


# UART: common code plus the MXC wrapper of the die (see maxim_mxc_uart.h)
capi_maxim_require_mxc_wrapper(uart "${_maxim_die_ai}" _maxim_uart_mxc)
capi_maxim_sources_ifdef(CONFIG_UART_MAXIM
    ${CMAKE_CURRENT_SOURCE_DIR}/platform/uart/maxim_capi_uart.c
    ${_maxim_uart_mxc})
capi_maxim_sources_ifdef(CONFIG_UART_STDIO_MAXIM ${CMAKE_CURRENT_SOURCE_DIR}/platform/maxim_capi_uart_stdio.c)
# GPIO: only the CMSIS name of the output-enable field differs per die
# (see maxim_mxc_gpio.h). MSDK uses gpio_ai85.c for AI parts.
capi_maxim_require_mxc_wrapper(gpio "${_maxim_die_ai}" _maxim_gpio_mxc)
capi_maxim_sources_ifdef(CONFIG_GPIO_MAXIM
    ${CMAKE_CURRENT_SOURCE_DIR}/platform/gpio/maxim_capi_gpio.c
    ${_maxim_gpio_mxc})
# SPI: the meNN die. MSDK has no spi_ai85.c, so MAX78000 uses spi_me17.c like
# MAX32655 (see maxim_mxc_spi.h for the arguments of each die).
capi_maxim_require_mxc_wrapper(spi "${_maxim_die}" _maxim_spi_mxc)
capi_maxim_sources_ifdef(CONFIG_SPI_MAXIM
    ${CMAKE_CURRENT_SOURCE_DIR}/platform/spi/maxim_capi_spi.c
    ${_maxim_spi_mxc})
capi_maxim_sources_ifdef(CONFIG_I2C_MAXIM        ${CMAKE_CURRENT_SOURCE_DIR}/platform/maxim_capi_i2c.c
    ${CMAKE_CURRENT_SOURCE_DIR}/platform/maxim_i2c_transaction.c)

target_include_directories(capi_maxim PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/platform
    ${CMAKE_CURRENT_SOURCE_DIR}/platform/uart
    ${CMAKE_CURRENT_SOURCE_DIR}/platform/spi
    ${CMAKE_CURRENT_SOURCE_DIR}/platform/gpio
    ${CAPI_DIR}/inc
)

if(DEFINED MAXIM_SDK_INCLUDE_DIRS)
    target_include_directories(capi_maxim PUBLIC ${MAXIM_SDK_INCLUDE_DIRS})
endif()

if(DEFINED MAXIM_SDK_COMPILE_DEFS)
    target_compile_definitions(capi_maxim PUBLIC ${MAXIM_SDK_COMPILE_DEFS})
endif()

if(TARGET maxim_periphdrivers)
    target_link_libraries(capi_maxim PUBLIC maxim_periphdrivers)
endif()

add_library(capi::maxim ALIAS capi_maxim)
