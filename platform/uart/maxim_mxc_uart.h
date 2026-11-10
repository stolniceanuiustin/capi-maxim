/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_mxc_uart.h
 *   @brief  The MSDK UART calls that differ between chips.
*******************************************************************************/
#ifndef MAXIM_MXC_UART_H
#define MAXIM_MXC_UART_H

/* Include mxc_device.h, not only uart.h. The MAX32650 uart.h does not
 * include mxc_errors.h, so E_NO_ERROR would be missing on that die. */
#include "mxc_device.h"
#include "uart.h"

/*
 * MSDK has one uart_<die>.c per die. Each one has its own MXC_UART_* signature
 * on top of the shared uart_rev<x>.c and uart_common.c.
 * Exactly one maxim_mxc_uart_<die>.c is built. It has the name of the
 * MSDK die that the build selects with MAXIM_CHIP_ME_SUFFIX (and the ai85
 * branch). Hence a wrapper always matches the header it wraps.
 * Do not name a wrapper after its signature. A chip descriptor that
 * claimed a signature once broke the MAX32662 build.
 *
 * Signatures, checked by compiling against each chip uart.h:
 *
 *   die    chip                MXC_UART_Init()          MXC_UART_SetFrequency()
 *   me10   MAX32650            (uart, baud)             (uart, baud)
 *   me11   MAX32660            (uart, baud, map)        (uart, baud)
 *   me12   MAX32662            (uart, baud, clk, map)   (uart, baud, clk)
 *   me14   MAX32665            (uart, baud, map)        (uart, baud)
 *   me15   MAX32670            (uart, baud, clk)        (uart, baud, clk)
 *   me17   MAX32655            (uart, baud, clk)        (uart, baud, clk)
 *   me18   MAX32690            (uart, baud, clk)        (uart, baud, clk)
 *   me21   MAX32672            (uart, baud, clk)        (uart, baud, clk)
 *   ai85   MAX78000            (uart, baud, clk)        (uart, baud, clk)
 *
 * MAX32662 is the only die with both a clock and a map argument. It is also
 * the only die where Init and SetFrequency have different arguments. For
 * this reason the wrapper pair does not depend on one "has a clock" flag.
 */

/**
 * @brief Call MXC_UART_Init() with the arguments of the active die.
 * @param uart - The UART registers.
 * @param baud - The baud rate.
 * @return The MSDK E_* code from MXC_UART_Init().
 */
int maxim_mxc_uart_init(mxc_uart_regs_t *uart, unsigned int baud);

/**
 * @brief Call MXC_UART_SetFrequency() with the arguments of the active die.
 * @param uart - The UART registers.
 * @param baud - The baud rate.
 *
 * The function ignores the MSDK return value. No die documents an error,
 * and the capi set_line_config() op cannot report one.
 */
void maxim_mxc_uart_set_baud(mxc_uart_regs_t *uart, unsigned int baud);

#endif /* MAXIM_MXC_UART_H */
