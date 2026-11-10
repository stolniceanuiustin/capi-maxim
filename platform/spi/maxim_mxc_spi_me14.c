/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_mxc_spi_me14.c
 *   @brief  SPI wrapper for MSDK die me14 (MAX32665).
 *           MXC_SPI_Init() takes a sys_map_t pin map. MAP_A is the only map
 *           that the supported boards use. MSDK says a map has no effect if
 *           the chip has only one valid mapping.
*******************************************************************************/

#include "maxim_mxc_spi.h"

int maxim_mxc_spi_init(mxc_spi_regs_t *spi, uint32_t num_native_cs, uint32_t hz)
{
	return MXC_SPI_Init(spi, 1, 0, (int)num_native_cs, 0, hz, MAP_A);
}
