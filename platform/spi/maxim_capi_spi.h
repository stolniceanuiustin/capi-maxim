/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_capi_spi.h
 *   @brief  SPI ops for CAPI on Maxim MCUs.
*******************************************************************************/
#ifndef MAXIM_CAPI_SPI_H
#define MAXIM_CAPI_SPI_H

#include "capi_spi.h"
#include "spi.h"
#include "gpio.h"

/**
 * @brief Board config for capi_spi_config.extra.
 *
 * This struct is optional. NULL means that every device uses a GPIO chip
 * select (cs_gpio). Use it for native chip select lines (native_cs) or for
 * a 3.3 V bus.
 */
struct maxim_spi_extra_config {
	/**
	 * Native SS lines (SS0..SS2) to mux to the SPI function, 0-3.
	 * MXC_SPI_Init() needs this number at init. The native_cs field of a
	 * device is only known at transfer time.
	 */
	uint32_t num_native_cs;
	/**
	 * Port of the pins to switch to VDDIOH (3.3 V) after MXC_SPI_Init().
	 * NULL keeps the MSDK default.
	 *
	 * Some chips ignore pins.vddioh in MXC_SPI_Init(). The MAX32690
	 * (spi_me18.c) applies gpio_cfg_spiN, which uses VDDIO (1.8 V). A 3.3 V
	 * device then reads as zeroes or garbage. A board names its bus pins
	 * and native SS pins here, and the backend sets VDDIOH on them.
	 * no-OS does the same with max_spi_init_param.vssel.
	 */
	mxc_gpio_regs_t *vddioh_port;
	/** Bitmask of the pins on vddioh_port to switch to VDDIOH. */
	uint32_t vddioh_pin_mask;
};

/** CAPI SPI ops for Maxim MCUs. */
extern const struct capi_spi_ops maxim_capi_spi_ops;

#endif /* MAXIM_CAPI_SPI_H */
