# Copyright (c) 2026 Analog Devices, Inc.
# SPDX-License-Identifier: BSD-3-Clause

# Chip descriptor for MAX32662 (Cortex-M4F, MSDK revb peripheral family).
# The GPIO call shape is the same as on the MAX32655. UART and SPI are not:
# see platform/uart/maxim_mxc_uart.h and platform/spi/maxim_mxc_spi.h.
set(MAXIM_CHIP_CPU_FLAGS "-mthumb -mcpu=cortex-m4 -mfloat-abi=softfp -mfpu=fpv4-sp-d16")
set(MAXIM_CHIP_MSDK_PERIPH_REV "revb")
set(MAXIM_CHIP_ME_SUFFIX "me12")
set(MAXIM_CHIP_TARGET_NUM "32662")
set(MAXIM_CHIP_TARGET_REV "0x4131")
set(MAXIM_CHIP_SPI_SRC_VARIANT "reva1")
set(MAXIM_CHIP_MXC_SPI_VERSION "v1")
set(MAXIM_CHIP_OPENOCD_TARGET "target/max32662.cfg")
set(MAXIM_CHIP_DEVICE_DIR "MAX32662")
set(MAXIM_CHIP_AI_VARIANT FALSE)
set(MAXIM_CHIP_HAS_WUT_SIMO FALSE)
set(MAXIM_CHIP_HAS_ICC_COMMON FALSE)
