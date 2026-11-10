# Copyright (c) 2026 Analog Devices, Inc.
# SPDX-License-Identifier: BSD-3-Clause

# Resolve the chip descriptor for TARGET.
#
# Every per-chip fact lives in one file, sdk/chips/<chip>.cmake. To add a chip,
# add one descriptor file. toolchain.cmake, maxim_platform_sdk.cmake and
# flash.cmake read it through this file.
#
# The descriptor is included, not added as a subdirectory. Its variables
# are visible to the caller in every context: toolchain.cmake (also inside
# try_compile()), capi_maxim_config_sdk() and capi_maxim_add_flash_target().
#
# Variables that a descriptor sets:
#   MAXIM_CHIP_CPU_FLAGS         Compiler CPU flags
#   MAXIM_CHIP_MSDK_PERIPH_REV   MSDK peripheral revision: reva, revb or revc
#   MAXIM_CHIP_ME_SUFFIX         MSDK die name, for example me17
#   MAXIM_CHIP_AI_VARIANT        TRUE if MSDK uses ai85 GPIO, UART, TMR, SYS, pins, LP
#   MAXIM_CHIP_TARGET_NUM        MSDK TARGET and TARGET_NUM definition
#   MAXIM_CHIP_TARGET_REV        MSDK silicon revision definition
#   MAXIM_CHIP_SPI_SRC_VARIANT   MSDK spi_<variant>.c to build
#   MAXIM_CHIP_MXC_SPI_VERSION   MSDK SPI API version, v1 or v2
#   MAXIM_CHIP_OPENOCD_TARGET    OpenOCD target config file
#   MAXIM_CHIP_DEVICE_DIR        Directory name under CMSIS/Device/Maxim
#   MAXIM_CHIP_HAS_WUT_SIMO      TRUE if the chip has WUT and SIMO drivers
#   MAXIM_CHIP_HAS_ICC_COMMON    TRUE if the chip needs icc_common.c
#   MAXIM_CHIP_NEEDS_LD_DEFSYM   TRUE if the linker script needs --defsym
#   MAXIM_CHIP_LD_DEFSYM         The --defsym values (only with the flag above)
#
# The UART and SPI call signatures are not descriptor fields. The MXC wrappers
# use the MSDK die instead. See platform/uart/maxim_mxc_uart.h and
# platform/spi/maxim_mxc_spi.h.

if(NOT TARGET)
    message(FATAL_ERROR "TARGET not set. Set TARGET in the board preset (e.g. max32655).")
endif()

set(_maxim_chip_file "${CMAKE_CURRENT_LIST_DIR}/chips/${TARGET}.cmake")
if(NOT EXISTS "${_maxim_chip_file}")
    file(GLOB _maxim_known_chips RELATIVE "${CMAKE_CURRENT_LIST_DIR}/chips" "${CMAKE_CURRENT_LIST_DIR}/chips/*.cmake")
    message(FATAL_ERROR
        "Unknown Maxim TARGET '${TARGET}' -- no sdk/chips/${TARGET}.cmake chip "
        "descriptor. Known chips: ${_maxim_known_chips}")
endif()
include("${_maxim_chip_file}")
