# Copyright (c) 2026 Analog Devices, Inc.
# SPDX-License-Identifier: BSD-3-Clause

# capi-maxim SDK wiring: the MSDK PeriphDrivers sources for the chip.
#
# The chip descriptor (sdk/chips/<chip>.cmake) selects the source variants.
# MSDK needs no code generation (capi-stm32 drives STM32CubeMX). Only the
# per-chip variant of a source (the "meNN" or "ai85" name) changes.
#
# Provides: capi_maxim_config_sdk(BUILD_TARGET). capi_create_application()
# calls it before it calls add_subdirectory() for capi-maxim.
#
# Save the directory here, at file scope. Inside a function,
# CMAKE_CURRENT_LIST_DIR is the directory of the calling list file, for
# example the application CMakeLists.txt, not of this file.
set(_maxim_sdk_dir "${CMAKE_CURRENT_LIST_DIR}")

function(capi_maxim_config_sdk BUILD_TARGET)
    include("${_maxim_sdk_dir}/maxim_chip_table.cmake")

    set(_pd "${MAXIM_LIBRARIES}/PeriphDrivers")
    set(_dev "${MAXIM_LIBRARIES}/CMSIS/Device/Maxim/${MAXIM_CHIP_DEVICE_DIR}")
    set(_me "${MAXIM_CHIP_ME_SUFFIX}")

    # MAX78000 has a CNN accelerator. MSDK names its GPIO, UART, TMR, SYS,
    # pins and LP sources "ai85" instead of "meNN". SPI, I2C, ICC and FLC keep
    # the meNN name. The list matches no-OS max78000/CMakeLists.txt. Do not
    # use ai85 for everything: sys_me17.c does not exist for this chip, and
    # the cross-compile failed. Only the source names differ. The public API
    # is the same as on the other revb chips, so the adapter layer needs no
    # MAX78000 code.
    if(MAXIM_CHIP_AI_VARIANT)
        set(_gpio_variant_src "${_pd}/Source/GPIO/gpio_ai85.c")
        set(_uart_variant_src "${_pd}/Source/UART/uart_ai85.c")
        set(_tmr_variant_src "${_pd}/Source/TMR/tmr_ai85.c")
        set(_sys_variant_src "${_pd}/Source/SYS/sys_ai85.c")
        set(_pins_variant_src "${_pd}/Source/SYS/pins_ai85.c")
        set(_lp_variant_src "${_pd}/Source/LP/lp_ai85.c")
    else()
        set(_gpio_variant_src "${_pd}/Source/GPIO/gpio_${_me}.c")
        set(_uart_variant_src "${_pd}/Source/UART/uart_${_me}.c")
        set(_tmr_variant_src "${_pd}/Source/TMR/tmr_${_me}.c")
        set(_sys_variant_src "${_pd}/Source/SYS/sys_${_me}.c")
        set(_pins_variant_src "${_pd}/Source/SYS/pins_${_me}.c")
        set(_lp_variant_src "${_pd}/Source/LP/lp_${_me}.c")
    endif()

    # UART and TMR also need the source of the peripheral revision, next to
    # the meNN or ai85 source. no-OS pairs them in the same way. On every
    # chip here, uart_<die>.c and tmr_<die>.c call the same revision
    # (MXC_UART_Rev*, MXC_TMR_Rev*), so one value is enough.
    if(NOT MAXIM_CHIP_MSDK_PERIPH_REV MATCHES "^rev[a-c]$")
        message(FATAL_ERROR
            "MAXIM_CHIP_MSDK_PERIPH_REV is '${MAXIM_CHIP_MSDK_PERIPH_REV}' for "
            "TARGET '${TARGET}' -- sdk/chips/${TARGET}.cmake must set it to the "
            "MSDK peripheral revision this chip uses (reva, revb or revc), the "
            "suffix of the Source/UART/uart_rev<x>.c its uart_<die>.c calls into.")
    endif()
    set(_uart_gen_src "${_pd}/Source/UART/uart_${MAXIM_CHIP_MSDK_PERIPH_REV}.c")
    set(_tmr_gen_src "${_pd}/Source/TMR/tmr_${MAXIM_CHIP_MSDK_PERIPH_REV}.c")

    # Only the MAX32655 has WUT (wake-up timer) and SIMO (single inductor
    # multiple output regulator) sources. The no-OS CMakeLists.txt of the other
    # chips has no WUT or SIMO section. A build of wut_${_me}.c and
    # simo_${_me}.c for all chips fails for chips without these files.
    set(_wut_simo_srcs "")
    if(MAXIM_CHIP_HAS_WUT_SIMO)
        list(APPEND _wut_simo_srcs
            ${_pd}/Source/WUT/wut_${_me}.c
            ${_pd}/Source/WUT/wut_reva.c
            ${_pd}/Source/SIMO/simo_${_me}.c
            ${_pd}/Source/SIMO/simo_reva.c
        )
    endif()

    # Only the no-OS CMakeLists.txt of the MAX32650 uses icc_common.c. The
    # other chips use icc_${_me}.c and icc_reva.c only. Add the file only
    # where no-OS has it.
    set(_icc_common_srcs "")
    if(MAXIM_CHIP_HAS_ICC_COMMON)
        list(APPEND _icc_common_srcs ${_pd}/Source/ICC/icc_common.c)
    endif()

    target_sources(${BUILD_TARGET} PRIVATE
        ${_uart_variant_src}
        ${_uart_gen_src}
        ${_pd}/Source/UART/uart_common.c
        ${_gpio_variant_src}
        ${_pd}/Source/GPIO/gpio_reva.c
        ${_pd}/Source/GPIO/gpio_common.c
        ${_tmr_variant_src}
        ${_tmr_gen_src}
        ${_pd}/Source/TMR/tmr_common.c
        ${_pd}/Source/SYS/mxc_delay.c
        ${_pins_variant_src}
        ${_sys_variant_src}
        ${_pd}/Source/SYS/nvic_table.c
        ${_pd}/Source/SYS/mxc_lock.c
        ${_pd}/Source/ICC/icc_${_me}.c
        ${_pd}/Source/ICC/icc_reva.c
        ${_icc_common_srcs}
        ${_pd}/Source/FLC/flc_${_me}.c
        ${_pd}/Source/FLC/flc_reva.c
        ${_pd}/Source/FLC/flc_common.c
        ${_wut_simo_srcs}
        ${_lp_variant_src}
        ${_pd}/Source/SPI/spi_${_me}.c
        ${_pd}/Source/SPI/spi_${MAXIM_CHIP_SPI_SRC_VARIANT}.c
        ${_pd}/Source/I2C/i2c_${_me}.c
        ${_pd}/Source/I2C/i2c_reva.c
        ${_dev}/Source/GCC/startup_${TARGET}.S
        ${_dev}/Source/heap.c
        ${_dev}/Source/system_${TARGET}.c
    )
    # Build the SPI and I2C PeriphDrivers for every chip, as for the other
    # peripherals. CONFIG_SPI_MAXIM and CONFIG_I2C_MAXIM gate only the ops
    # files in CMakeLists.txt. The linker drops unused objects.
    #
    # spi_${SPI_SRC_VARIANT}.c and i2c_reva.c call MXC_DMA_(RevA_)?Init,
    # AcquireChannel, ReleaseChannel and DeInit in their own Init and Shutdown,
    # also for blocking transfers. Without the DMA sources the link fails with
    # "undefined reference to MXC_DMA_RevA_ReleaseChannel". This does not add
    # a CAPI DMA interface. It only gives MSDK the objects it needs to link.
    target_sources(${BUILD_TARGET} PRIVATE
        ${_pd}/Source/DMA/dma_reva.c
        ${_pd}/Source/DMA/dma_${_me}.c
    )

    target_include_directories(${BUILD_TARGET} PRIVATE
        ${_pd}/Source/UART
        ${_pd}/Source/ICC
        ${_pd}/Source/SPI
        ${_pd}/Source/I2C
        ${_pd}/Source/DMA
    )

    set(_maxim_include_dirs
        ${_pd}/Include/RTC
        ${_pd}/Include/ICC
        ${_pd}/Include/WUT
        ${_pd}/Include/FLC
        ${_pd}/Include/SYS
        ${_pd}/Include/TMR
        ${_pd}/Include/GPIO
        ${_pd}/Include/UART
        ${_pd}/Include/SPI
        ${_pd}/Include/I2C
        ${_pd}/Include/${MAXIM_CHIP_DEVICE_DIR}
        ${MAXIM_LIBRARIES}/CMSIS/5.9.0/Core/Include
        ${_dev}/Include
    )
    target_include_directories(${BUILD_TARGET} PUBLIC ${_maxim_include_dirs})

    # TARGET_REV selects the IP block variants of the silicon revision (see
    # mxc_device.h). 0x4131 ("A1") is the MSDK default of every chip here
    # (the TARGET_REV default in each <chip>.mk).
    set(_maxim_compile_defs
        TARGET_NUM=${MAXIM_CHIP_TARGET_NUM}
        TARGET=${MAXIM_CHIP_TARGET_NUM}
        TARGET_REV=${MAXIM_CHIP_TARGET_REV}
        MXC_SPI_VERSION=${MAXIM_CHIP_MXC_SPI_VERSION}
    )
    target_compile_definitions(${BUILD_TARGET} PUBLIC ${_maxim_compile_defs})

    # CMakeLists.txt of capi-maxim runs after this function, in the same
    # directory scope. It sees these plain variables (see the
    # if(DEFINED MAXIM_SDK_INCLUDE_DIRS) block there).
    set(MAXIM_SDK_INCLUDE_DIRS ${_maxim_include_dirs} PARENT_SCOPE)
    set(MAXIM_SDK_COMPILE_DEFS ${_maxim_compile_defs} PARENT_SCOPE)
    # Pass the die name to CMakeLists.txt. It selects the MXC wrapper
    # (platform/<periph>/maxim_mxc_<periph>_<die>.c) with the same value
    # that selects <periph>_<die>.c above.
    set(MAXIM_CHIP_ME_SUFFIX ${MAXIM_CHIP_ME_SUFFIX} PARENT_SCOPE)
    set(MAXIM_CHIP_AI_VARIANT ${MAXIM_CHIP_AI_VARIANT} PARENT_SCOPE)

    # The linker script name is not the same for all chips. Use the first
    # file that exists:
    #
    # 1. <target>_arm.ld. The MAX32655 and MAX78000 have an ARM core and a
    #    RISC-V core. Their <target>.ld uses symbols (_ARM_FLASH_SIZE,
    #    _ARM_SRAM_ORIGIN and others) that the MSDK memory.mk defines only
    #    with RISCV_LOAD=1. An ARM-only build does not define them, and the
    #    link fails with "invalid origin/length for memory region".
    #    <target>_arm.ld is the self-contained ARM-only script.
    # 2. <target>.ld. The single-core chips (MAX32650, 60, 62, 65, 70, 72) have
    #    fixed ORIGIN and LENGTH values. The MAX32690 has two cores, but its
    #    <target>.ld is the ARM script and defines ARM_FLASH_ORIGIN and
    #    ARM_SRAM_ORIGIN itself. max32690_riscv.ld is for the RISC-V core.
    #
    # Stop with an error if neither file exists, for a future chip.
    set(_linker_script "${_dev}/Source/GCC/${TARGET}_arm.ld")
    if(NOT EXISTS "${_linker_script}")
        set(_linker_script "${_dev}/Source/GCC/${TARGET}.ld")
    endif()
    if(NOT EXISTS "${_linker_script}")
        message(FATAL_ERROR
            "Maxim linker script not found: neither ${TARGET}_arm.ld nor "
            "${TARGET}.ld exist under ${_dev}/Source/GCC")
    endif()
    target_link_options(${BUILD_TARGET} PRIVATE
        -T${_linker_script}
        -L${_dev}/Source/GCC
    )

    # The linker script of some chips (the MAX32690) uses memory symbols
    # (_FLASH_ORIGIN, _SRAM_SIZE and others) that no MSDK build defines, also
    # not the MSDK Makefile build for an ARM-only link. no-OS passes them with
    # -Wl,--defsym in memory_layout.cmake. This code does the same, with the
    # values from the chip descriptor.
    if(MAXIM_CHIP_NEEDS_LD_DEFSYM)
        foreach(_defsym ${MAXIM_CHIP_LD_DEFSYM})
            target_link_options(${BUILD_TARGET} PRIVATE -Wl,--defsym,${_defsym})
        endforeach()
    endif()
endfunction()
