# Copyright (c) 2026 Analog Devices, Inc.
# SPDX-License-Identifier: BSD-3-Clause

# Chip descriptor for MAX32660 (MSDK reva peripheral family).
# MXC_UART_Init(uart, baud, sys_map_t map) takes a pin map, unlike the
# MAX32650. MXC_SPI_Init(..., hz) has no pins or map argument, like the
# MAX32650 and unlike the MAX32665.
set(MAXIM_CHIP_CPU_FLAGS "-mthumb -mcpu=cortex-m4 -mfloat-abi=softfp -mfpu=fpv4-sp-d16")
set(MAXIM_CHIP_MSDK_PERIPH_REV "reva")
set(MAXIM_CHIP_ME_SUFFIX "me11")
set(MAXIM_CHIP_TARGET_NUM "32660")
set(MAXIM_CHIP_TARGET_REV "0x4131")
set(MAXIM_CHIP_SPI_SRC_VARIANT "reva1")
set(MAXIM_CHIP_MXC_SPI_VERSION "v1")
set(MAXIM_CHIP_OPENOCD_TARGET "target/max32660.cfg")
set(MAXIM_CHIP_DEVICE_DIR "MAX32660")
set(MAXIM_CHIP_AI_VARIANT FALSE)
set(MAXIM_CHIP_HAS_WUT_SIMO FALSE)
set(MAXIM_CHIP_HAS_ICC_COMMON FALSE)
