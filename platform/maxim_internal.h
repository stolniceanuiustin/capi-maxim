/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_internal.h
 *   @brief  Private declarations shared by the capi-maxim platform files.
 *           Application code must not include this file.
*******************************************************************************/
#ifndef MAXIM_INTERNAL_H
#define MAXIM_INTERNAL_H

#include <stdint.h>

/**
 * @brief Get the milliseconds elapsed since capi_platform_init().
 * @return Tick count in milliseconds. The SysTick handler increments it.
 */
uint32_t maxim_get_tick_ms(void);

#endif /* MAXIM_INTERNAL_H */
