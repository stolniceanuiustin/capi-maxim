/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   parameters.c
 *   @brief  MAX78000FTHR board support data.
 *           The configs are weak, so an application can replace them.
*******************************************************************************/

#include "parameters.h"
#include "maxim_capi_uart.h"
#include <stddef.h>

/* Weak symbols. An application can replace them with its own bsp_* symbols. */
__attribute__((weak)) struct capi_uart_config bsp_uart_cfg = {
	.ops = &maxim_capi_uart_ops,
	.identifier = CONSOLE_UART_ID,
};

#ifdef CONFIG_GPIO_MAXIM

#include "maxim_capi_gpio.h"
#include "mxc_device.h"

/* LED port. It is the physical GPIO2 port on this board. */
__attribute__((weak)) struct maxim_gpio_extra_config bsp_gpio0_extra = {
	.port = MXC_GPIO2,
};

__attribute__((weak)) struct capi_gpio_port_config bsp_gpio0_cfg = {
	.ops = &maxim_capi_gpio_ops,
	.num_pins = 32,
	.extra = &bsp_gpio0_extra,
};

/* Button ports. They are the physical GPIO0 (SW1) and GPIO1 (SW2). */
__attribute__((weak)) struct maxim_gpio_extra_config bsp_button1_gpio_extra = {
	.port = MXC_GPIO0,
};

__attribute__((weak)) struct capi_gpio_port_config bsp_button1_gpio_cfg = {
	.ops = &maxim_capi_gpio_ops,
	.num_pins = 32,
	.extra = &bsp_button1_gpio_extra,
};

__attribute__((weak)) struct maxim_gpio_extra_config bsp_button2_gpio_extra = {
	.port = MXC_GPIO1,
};

__attribute__((weak)) struct capi_gpio_port_config bsp_button2_gpio_cfg = {
	.ops = &maxim_capi_gpio_ops,
	.num_pins = 32,
	.extra = &bsp_button2_gpio_extra,
};

__attribute__((weak)) struct capi_gpio_pin bsp_led_red = {
	.port_handle = NULL,
	.number = LED_RED_PIN,
};

__attribute__((weak)) struct capi_gpio_pin bsp_led_green = {
	.port_handle = NULL,
	.number = LED_GREEN_PIN,
};

__attribute__((weak)) struct capi_gpio_pin bsp_led_blue = {
	.port_handle = NULL,
	.number = LED_BLUE_PIN,
};

__attribute__((weak)) struct capi_gpio_pin bsp_button1 = {
	.port_handle = NULL,
	.number = BUTTON1_PIN,
};

__attribute__((weak)) struct capi_gpio_pin bsp_button2 = {
	.port_handle = NULL,
	.number = BUTTON2_PIN,
};

#endif /* CONFIG_GPIO_MAXIM */
