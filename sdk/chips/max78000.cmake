# Copyright (c) 2026 Analog Devices, Inc.
# SPDX-License-Identifier: BSD-3-Clause

# Chip descriptor for MAX78000 (MSDK revb peripheral family).
# The UART, SPI and GPIO call shapes are the same as on the MAX32655 (checked
# in PeriphDrivers/Include/MAX78000/{uart,spi,gpio}.h). The chip has a CNN
# accelerator, and MSDK has "ai85" sources for GPIO, UART and TMR. This only
# changes which MSDK files are built (see MAXIM_CHIP_AI_VARIANT in
# maxim_platform_sdk.cmake). The adapter layer needs no MAX78000 code.
set(MAXIM_CHIP_CPU_FLAGS "-mthumb -mcpu=cortex-m4 -mfloat-abi=softfp -mfpu=fpv4-sp-d16")
set(MAXIM_CHIP_MSDK_PERIPH_REV "revb")
set(MAXIM_CHIP_ME_SUFFIX "me17")
set(MAXIM_CHIP_TARGET_NUM "78000")
set(MAXIM_CHIP_TARGET_REV "0x4131")
set(MAXIM_CHIP_SPI_SRC_VARIANT "reva1")
set(MAXIM_CHIP_MXC_SPI_VERSION "v1")
set(MAXIM_CHIP_OPENOCD_TARGET "target/max78000.cfg")
set(MAXIM_CHIP_DEVICE_DIR "MAX78000")
set(MAXIM_CHIP_AI_VARIANT TRUE)
set(MAXIM_CHIP_HAS_WUT_SIMO FALSE)
set(MAXIM_CHIP_HAS_ICC_COMMON FALSE)
