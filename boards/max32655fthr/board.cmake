# Copyright (c) 2026 Analog Devices, Inc.
# SPDX-License-Identifier: BSD-3-Clause

# Board setup for max32655fthr: BSP location and compile definitions
get_filename_component(_BOARD_DIR "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)

set(CAPI_MAXIM_BOARD_BSP_DIR "${_BOARD_DIR}/bsp")
set(CAPI_MAXIM_BOARD_BSP_SRC "${_BOARD_DIR}/bsp/parameters.c")

# Forward the CONFIG_* symbols that parameters.h tests. Kconfig symbols
# exist only as CMake cache variables (see capi/sdk/cmake/kconfig.cmake), not
# in a C header. parameters.h declares the GPIO, SPI and I2C configs
# only if project.conf enables the interface.
if(CONFIG_GPIO_MAXIM)
    add_compile_definitions(CONFIG_GPIO_MAXIM)
endif()
if(CONFIG_SPI_MAXIM)
    add_compile_definitions(CONFIG_SPI_MAXIM)
endif()
if(CONFIG_I2C_MAXIM)
    add_compile_definitions(CONFIG_I2C_MAXIM)
endif()
