/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_mxc_uart_me10.c
 *   @brief  UART wrapper for MSDK die me10 (MAX32650).
 *           Init and SetFrequency take only the baud rate.
 *           See maxim_mxc_uart.h for all dies.
*******************************************************************************/

#include "maxim_mxc_uart.h"

int maxim_mxc_uart_init(mxc_uart_regs_t *uart, unsigned int baud)
{
	return MXC_UART_Init(uart, baud);
}

void maxim_mxc_uart_set_baud(mxc_uart_regs_t *uart, unsigned int baud)
{
	(void)MXC_UART_SetFrequency(uart, baud);
}
