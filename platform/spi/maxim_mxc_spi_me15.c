/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_mxc_spi_me15.c
 *   @brief  SPI wrapper for MSDK die me15 (MAX32670).
 *           MXC_SPI_Init() has no pin or map argument on this die.
 *           The numSlaves argument sets how many SS lines to mux. The clock,
 *           MISO and MOSI pins are always muxed. See maxim_mxc_spi.h.
*******************************************************************************/

#include "maxim_mxc_spi.h"

int maxim_mxc_spi_init(mxc_spi_regs_t *spi, uint32_t num_native_cs, uint32_t hz)
{
	return MXC_SPI_Init(spi, 1, 0, (int)num_native_cs, 0, hz);
}
