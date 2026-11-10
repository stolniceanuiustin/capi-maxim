# Copyright (c) 2026 Analog Devices, Inc.
# SPDX-License-Identifier: BSD-3-Clause

# Chip descriptor for MAX32665 (MSDK reva peripheral family).
# This chip differs most in reva. MXC_UART_Init(uart, baud, sys_map_t map)
# and MXC_SPI_Init(..., hz, sys_map_t map) both take a pin map. The MAX32650
# and MAX32660 SPI_Init has no map. The chip has two I2C buses and two DMA
# controllers (no-OS driver). The I2C adapter (MXC_I2C_Init and
# MXC_I2C_MasterTransaction) is the same on all chips and needs no override.
set(MAXIM_CHIP_CPU_FLAGS "-mthumb -mcpu=cortex-m4 -mfloat-abi=softfp -mfpu=fpv4-sp-d16")
set(MAXIM_CHIP_MSDK_PERIPH_REV "reva")
set(MAXIM_CHIP_ME_SUFFIX "me14")
set(MAXIM_CHIP_TARGET_NUM "32665")
set(MAXIM_CHIP_TARGET_REV "0x4131")
set(MAXIM_CHIP_SPI_SRC_VARIANT "reva1")
set(MAXIM_CHIP_MXC_SPI_VERSION "v1")
set(MAXIM_CHIP_OPENOCD_TARGET "target/max32665.cfg")
set(MAXIM_CHIP_DEVICE_DIR "MAX32665")
set(MAXIM_CHIP_AI_VARIANT FALSE)
set(MAXIM_CHIP_HAS_WUT_SIMO FALSE)
set(MAXIM_CHIP_HAS_ICC_COMMON FALSE)
