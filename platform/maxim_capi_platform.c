/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_capi_platform.c
 *   @brief  Platform init, millisecond tick and stdio entry point.
*******************************************************************************/

#include "mxc_device.h"
#include "capi_platform.h"
#include <errno.h>
#include "capi_uart.h"
#include "maxim_internal.h"

extern uint32_t SystemCoreClock;

static volatile uint32_t maxim_tick_ms;

void SysTick_Handler(void)
{
	capi_platform_tick();
}

/**
 * @brief Start the 1 ms SysTick used by capi_wait_ms() and capi_uptime().
 * @return 0 in case of success.
 *
 * The startup file calls SystemInit() before main(), so this function does not.
 */
int capi_platform_init(void)
{
	SysTick_Config(SystemCoreClock / 1000U);

	return 0;
}

/**
 * @brief Get the core clock frequency.
 * @param clock_hz - Where to store the frequency in Hz.
 * @return 0 in case of success, -EINVAL if clock_hz is NULL.
 */
int capi_platform_get_clock_hz(uint64_t *clock_hz)
{
	if (!clock_hz)
		return -EINVAL;

	*clock_hz = SystemCoreClock;

	return 0;
}

/**
 * @brief Count one millisecond. The SysTick handler calls this function.
 */
void capi_platform_tick(void)
{
	maxim_tick_ms++;
}

/**
 * @brief Get the milliseconds elapsed since capi_platform_init().
 * @return Tick count in milliseconds.
 */
uint32_t maxim_get_tick_ms(void)
{
	return maxim_tick_ms;
}

int maxim_uart_stdio_enable(struct capi_uart_handle *handle);

/**
 * @brief Route stdout and stderr to a UART.
 * @param handle - The UART handle.
 * @return 0 in case of success, negative errno otherwise.
 */
int capi_stdio_init(struct capi_uart_handle *handle)
{
	return maxim_uart_stdio_enable(handle);
}
