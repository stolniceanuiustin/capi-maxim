/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_capi_time.c
 *   @brief  Delay and uptime for CAPI. Uses the SysTick timer.
*******************************************************************************/

#include <stdint.h>
#include "mxc_device.h"
#include "capi_time.h"
#include "maxim_internal.h"

extern uint32_t SystemCoreClock;

/**
 * @brief Busy-wait for a number of core clock cycles.
 * @param cycles - Number of cycles to wait.
 *
 * Sum the deltas of the SysTick->VAL down-counter. This handles counter
 * reloads. The SysTick interrupt does not affect the result.
 *
 * Do not use the DWT cycle counter. On the MAX32655FTHR, DWT->CYCCNT stays
 * at zero, even with DEMCR.TRCENA and DWT->CTRL.CYCCNTENA set. A wait loop
 * on that counter never ends.
 */
static void maxim_wait_cycles(uint32_t cycles)
{
	uint32_t load = SysTick->LOAD;
	uint32_t prev = SysTick->VAL;
	uint32_t elapsed = 0;

	while (elapsed < cycles) {
		uint32_t cur = SysTick->VAL;

		if (cur <= prev)
			elapsed += prev - cur;
		else
			/* The counter reloaded at least once */
			elapsed += prev + (load - cur) + 1;
		prev = cur;
	}
}

/**
 * @brief Busy-wait for at least a number of microseconds.
 * @param us - Time to wait in microseconds.
 *
 * Whole milliseconds use capi_wait_ms_impl(). The remainder uses
 * maxim_wait_cycles().
 */
void capi_wait_us_impl(uint32_t us)
{
	uint32_t whole_ms = us / 1000U;
	uint32_t rem_us = us % 1000U;

	if (whole_ms)
		capi_wait_ms_impl(whole_ms);

	if (rem_us)
		maxim_wait_cycles((SystemCoreClock / 1000000U) * rem_us);
}

/**
 * @brief Busy-wait for at least a number of milliseconds.
 * @param ms - Time to wait in milliseconds.
 *
 * This function needs the tick counter that capi_platform_init() starts.
 */
void capi_wait_ms_impl(uint32_t ms)
{
	uint32_t start = maxim_get_tick_ms();

	while ((maxim_get_tick_ms() - start) < ms)
		;
}

/**
 * @brief Get the uptime since capi_platform_init().
 * @param us - Where to store the uptime in microseconds.
 * @return 0 in case of success.
 *
 * The uptime is the millisecond tick plus the elapsed part of the current
 * SysTick period.
 */
int capi_uptime_impl(uint64_t *us)
{
	uint32_t ms1, ms2, val;
	uint32_t load = SysTick->LOAD;
	uint32_t cycles_per_us = SystemCoreClock / 1000000U;

	/* The tick and SysTick->VAL reads are not atomic. A reload between
	 * them makes the uptime step backwards, so read again if the tick changed. */
	do {
		ms1 = maxim_get_tick_ms();
		val = SysTick->VAL;
		ms2 = maxim_get_tick_ms();
	} while (ms1 != ms2);

	*us = (uint64_t)ms2 * 1000U + (load - val) / cycles_per_us;

	return 0;
}
