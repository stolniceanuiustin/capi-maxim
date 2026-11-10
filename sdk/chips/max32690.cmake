# Copyright (c) 2026 Analog Devices, Inc.
# SPDX-License-Identifier: BSD-3-Clause

# Chip descriptor for MAX32690 (Cortex-M4F, MSDK revb peripheral family).
# The UART, SPI and GPIO call shapes are the same as on the MAX32655 (checked
# in PeriphDrivers/Include/MAX32690/{uart,spi,gpio}.h). The SPI pins struct
# has one more field (drvstr). See platform/spi/maxim_mxc_spi.h.
set(MAXIM_CHIP_CPU_FLAGS "-mthumb -mcpu=cortex-m4 -mfloat-abi=softfp -mfpu=fpv4-sp-d16")
set(MAXIM_CHIP_MSDK_PERIPH_REV "revb")
set(MAXIM_CHIP_ME_SUFFIX "me18")
set(MAXIM_CHIP_TARGET_NUM "32690")
set(MAXIM_CHIP_TARGET_REV "0x4131")
set(MAXIM_CHIP_SPI_SRC_VARIANT "reva1")
set(MAXIM_CHIP_MXC_SPI_VERSION "v1")
set(MAXIM_CHIP_OPENOCD_TARGET "target/max32690.cfg")
set(MAXIM_CHIP_DEVICE_DIR "MAX32690")
set(MAXIM_CHIP_AI_VARIANT FALSE)
set(MAXIM_CHIP_HAS_WUT_SIMO FALSE)
set(MAXIM_CHIP_HAS_ICC_COMMON FALSE)

# The MAX32690 has an ARM core and a RISC-V core. Unlike the MAX32655 and
# MAX78000, it has no max32690_arm.ld. Its max32690.ld uses the symbols
# _FLASH_ORIGIN, _SRAM_ORIGIN and others. No defsym exists in the gcc.mk
# chain of the installed MSDK, so a single-core MSDK build does not define
# them. no-OS passes them as -Wl,--defsym in
# drivers/platform/maxim/max32690/memory_layout.cmake. These are the same
# values. The linker script subtracts the RISC-V sizes to get ARM_FLASH_SIZE
# and ARM_SRAM_SIZE, so an ARM-only build also needs them.
set(MAXIM_CHIP_NEEDS_LD_DEFSYM TRUE)
set(MAXIM_CHIP_LD_DEFSYM
    "_FLASH_ORIGIN=0x10000000"
    "_FLASH_SIZE=0x340000"
    "_PAL_NVM_SIZE=0x0"
    "_SRAM_ORIGIN=0x20000000"
    "_SRAM_SIZE=0x100000"
    "_RISCV_FLASH_ORIGIN=0x10300000"
    "_RISCV_FLASH_SIZE=0x40000"
    "_RISCV_SRAM_ORIGIN=0x20100000"
    "_RISCV_SRAM_SIZE=0x20000"
    "_MAILBOX_SIZE=0"
)
