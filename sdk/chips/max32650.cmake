# Copyright (c) 2026 Analog Devices, Inc.
# SPDX-License-Identifier: BSD-3-Clause

# Chip descriptor for MAX32650 (MSDK reva peripheral family).
# This chip is the exception in reva. MXC_UART_Init(uart, baud) has no clock
# or map argument (revb takes a clock, MAX32660 and MAX32665 take a map).
# MXC_SPI_Init(..., hz) has no pins or map argument. See
# platform/uart/maxim_mxc_uart_me10.c and platform/spi/maxim_mxc_spi_me10.c.
set(MAXIM_CHIP_CPU_FLAGS "-mthumb -mcpu=cortex-m4 -mfloat-abi=softfp -mfpu=fpv4-sp-d16")
set(MAXIM_CHIP_MSDK_PERIPH_REV "reva")
set(MAXIM_CHIP_ME_SUFFIX "me10")
set(MAXIM_CHIP_TARGET_NUM "32650")
set(MAXIM_CHIP_TARGET_REV "0x4131")
set(MAXIM_CHIP_SPI_SRC_VARIANT "reva1")
set(MAXIM_CHIP_MXC_SPI_VERSION "v1")
set(MAXIM_CHIP_OPENOCD_TARGET "target/max32650.cfg")
set(MAXIM_CHIP_DEVICE_DIR "MAX32650")
set(MAXIM_CHIP_AI_VARIANT FALSE)
set(MAXIM_CHIP_HAS_WUT_SIMO FALSE)
set(MAXIM_CHIP_HAS_ICC_COMMON TRUE)
