/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_mxc_gpio_me11.c
 *   @brief  GPIO wrapper for MSDK die me11 (MAX32660).
 *           CMSIS names the output-enable field "out_en" on this die.
 *           See maxim_mxc_gpio.h for all dies.
*******************************************************************************/

#include "maxim_mxc_gpio.h"

uint32_t maxim_mxc_gpio_out_en(mxc_gpio_regs_t *port)
{
	return port->out_en;
}
