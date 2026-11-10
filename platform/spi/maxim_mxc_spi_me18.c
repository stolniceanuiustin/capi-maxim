/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_mxc_spi_me18.c
 *   @brief  SPI wrapper for MSDK die me18 (MAX32690).
 *           MXC_SPI_Init() takes an mxc_spi_pins_t like me17, plus drvstr.
 *           The wrapper leaves drvstr at zero. This keeps the reset drive
 *           strength.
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
	/* MSDK ignores this field on this die. It applies gpio_cfg_spiN, which
	 * uses VDDIO (1.8 V). For 3.3 V, the board sets maxim_spi_extra_config
	 * vddioh_port. maxim_capi_spi.c applies it after this call. */
	pins.vddioh = true;

	return MXC_SPI_Init(spi, 1, 0, (int)num_native_cs, 0, hz, pins);
}
