/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_mxc_spi_me17.c
 *   @brief  SPI wrapper for MSDK die me17 (MAX32655 and MAX78000).
 *           MSDK has no spi_ai85.c, so MAX78000 uses this die.
 *           MXC_SPI_Init() takes an mxc_spi_pins_t that names the pins to mux.
*******************************************************************************/

#include "maxim_mxc_spi.h"

int maxim_mxc_spi_init(mxc_spi_regs_t *spi, uint32_t num_native_cs, uint32_t hz)
{
	mxc_spi_pins_t pins = { 0 };

	pins.clock = true;
	pins.miso = true;
	pins.mosi = true;
	pins.ss0 = num_native_cs > 0;
	pins.ss1 = num_native_cs > 1;
	pins.ss2 = num_native_cs > 2;
	/* Use VDDIOH for any external device. Bench result (MAX32655FTHR and an
	 * ADXL355 board on SPI1/J9): with VDDIO (the zero default), a MOSI to
	 * MISO loopback worked, but a 3.3 V device returned zeroes or corrupt
	 * data. In the loopback both ends use the same threshold, so it hides
	 * the error. MSDK board.c uses vddioh for the QSPI flash of this board. */
	pins.vddioh = true;

	return MXC_SPI_Init(spi, 1, 0, (int)num_native_cs, 0, hz, pins);
}
