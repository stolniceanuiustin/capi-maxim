/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_capi_gpio.h
 *   @brief  GPIO ops for CAPI on Maxim MCUs.
*******************************************************************************/
#ifndef MAXIM_CAPI_GPIO_H
#define MAXIM_CAPI_GPIO_H

#include "capi_gpio.h"
#include "gpio.h"

/**
 * @brief Board config for capi_gpio_port_config.extra.
 * capi-stm32 uses the same method (struct stm32_gpio_extra_config).
 */
struct maxim_gpio_extra_config {
	/** The GPIO port registers, for example MXC_GPIO0. */
	mxc_gpio_regs_t *port;
};

/** CAPI GPIO ops for Maxim MCUs. */
extern const struct capi_gpio_ops maxim_capi_gpio_ops;

#endif /* MAXIM_CAPI_GPIO_H */
