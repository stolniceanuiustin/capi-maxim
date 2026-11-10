/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_mxc_gpio_me21.c
 *   @brief  GPIO wrapper for MSDK die me21 (MAX32672).
 *           CMSIS names the output-enable field "out_en" on this die.
 *           See maxim_mxc_gpio.h for all dies.
*******************************************************************************/

#include "maxim_mxc_gpio.h"

uint32_t maxim_mxc_gpio_out_en(mxc_gpio_regs_t *port)
{
	return port->outen;
}
