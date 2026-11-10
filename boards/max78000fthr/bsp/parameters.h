/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   parameters.h
 *   @brief  MAX78000FTHR board pins and CAPI configs.
 *           The console UART and the LED and button pins come from the MSDK board BSP
 *           Libraries/Boards/MAX78000/FTHR_RevA (Source/board.c and Include/board.h).
*******************************************************************************/
#ifndef BOARD_PARAMETERS_H
#define BOARD_PARAMETERS_H

#include "capi_uart.h"
#include "capi_gpio.h"

/* Console UART */
#define CONSOLE_UART_ID 0
#define CONSOLE_BAUD    115200

extern struct capi_uart_config bsp_uart_cfg;

#ifdef CONFIG_GPIO_MAXIM

/* RGB LED, all on the physical GPIO2 port. The port config is named
 * bsp_gpio0_cfg, the name an application can expect on every board. */
#define LED_RED_PIN   0
#define LED_GREEN_PIN 1
#define LED_BLUE_PIN  2

/* Buttons (active low, on-board pull-ups): SW1 on GPIO0, SW2 on GPIO1.
 * The LED naming above does not cover them, so their port configs have the
 * physical names. */
#define BUTTON1_PIN 2
#define BUTTON2_PIN 7

extern struct capi_gpio_port_config bsp_gpio0_cfg;
extern struct capi_gpio_port_config bsp_button1_gpio_cfg;
extern struct capi_gpio_port_config bsp_button2_gpio_cfg;
extern struct capi_gpio_pin bsp_led_red;
extern struct capi_gpio_pin bsp_led_green;
extern struct capi_gpio_pin bsp_led_blue;
extern struct capi_gpio_pin bsp_button1;
extern struct capi_gpio_pin bsp_button2;

#endif /* CONFIG_GPIO_MAXIM */

#endif /* BOARD_PARAMETERS_H */
