/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_mxc_spi_me12.c
 *   @brief  SPI wrapper for MSDK die me12 (MAX32662).
 *           MXC_SPI_Init() takes an mxc_spi_pins_t. Only the type name is the
 *           same as on me17 and me18. This struct has no ss1 or ss2. It has
 *           vssel instead of vddioh, and a map_a field instead of a separate
 *           map argument.
*******************************************************************************/

#include "maxim_mxc_spi.h"

int maxim_mxc_spi_init(mxc_spi_regs_t *spi, uint32_t num_native_cs, uint32_t hz)
{
	mxc_spi_pins_t pins = { 0 };

	/* Only SS0 exists on this die. Reject a request for more lines. */
	if (num_native_cs > 1)
		return E_BAD_PARAM;

	pins.clock = true;
	pins.miso = true;
	pins.mosi = true;
	pins.ss0 = num_native_cs > 0;
	/* The vssel field is the vddioh field of me17. See that file for why
	 * 3.3 V devices need the higher supply. */
	pins.vssel = true;
	/* Use the MAP_A pin group of SPI1, as me14 does */
	pins.map_a = true;

	return MXC_SPI_Init(spi, 1, 0, (int)num_native_cs, 0, hz, pins);
}
