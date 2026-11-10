# Copyright (c) 2026 Analog Devices, Inc.
# SPDX-License-Identifier: BSD-3-Clause

# Chip descriptor for MAX32655 (Cortex-M4F, MSDK revb peripheral family).
# This is the first chip and the one verified on hardware.
set(MAXIM_CHIP_CPU_FLAGS "-mthumb -mcpu=cortex-m4 -mfloat-abi=softfp -mfpu=fpv4-sp-d16")
set(MAXIM_CHIP_MSDK_PERIPH_REV "revb")
set(MAXIM_CHIP_ME_SUFFIX "me17")
set(MAXIM_CHIP_TARGET_NUM "32655")
set(MAXIM_CHIP_TARGET_REV "0x4131")
set(MAXIM_CHIP_SPI_SRC_VARIANT "reva1")
set(MAXIM_CHIP_MXC_SPI_VERSION "v1")
set(MAXIM_CHIP_OPENOCD_TARGET "target/max32655.cfg")
set(MAXIM_CHIP_DEVICE_DIR "MAX32655")
set(MAXIM_CHIP_AI_VARIANT FALSE)
set(MAXIM_CHIP_HAS_WUT_SIMO TRUE)
set(MAXIM_CHIP_HAS_ICC_COMMON FALSE)
