/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_mxc_uart_me14.c
 *   @brief  UART wrapper for MSDK die me14 (MAX32665).
 *           Init takes a pin map.
 *           SetFrequency takes only the baud rate.
 *           See maxim_mxc_uart.h for all dies.
*******************************************************************************/

#include "maxim_mxc_uart.h"

int maxim_mxc_uart_init(mxc_uart_regs_t *uart, unsigned int baud)
{
	return MXC_UART_Init(uart, baud, MAP_A);
}

void maxim_mxc_uart_set_baud(mxc_uart_regs_t *uart, unsigned int baud)
{
	(void)MXC_UART_SetFrequency(uart, baud);
}
