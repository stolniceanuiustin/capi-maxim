/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   parameters.h
 *   @brief  MAX32690FTHR board pins and CAPI configs.
 *           The console UART and the LED and button pins come from the MSDK board BSP
 *           Libraries/Boards/MAX32690/FTHR (Source/board.c and Include/board.h).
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

/*
 * RGB LED: red is on the physical GPIO0 port. Green and blue are on the
 * physical GPIO2 port.
 *
 * Known limitation: an application that uses bsp_gpio0_cfg as the
 * port_handle for every LED is right for bsp_led_red only. Green and blue
 * need GPIO2, so it drives the wrong port for them on this board. Untested
 * on hardware. A fix needs one port config per pin.
 */
#define LED_RED_PIN   14
#define LED_GREEN_PIN 24
#define LED_BLUE_PIN  25

/* Buttons, physical GPIO1 (active low, on-board pull-ups). The LED naming
 * above does not cover them, so they have their own port config. */
#define BUTTON1_PIN 14
#define BUTTON2_PIN 15

extern struct capi_gpio_port_config bsp_gpio0_cfg;
extern struct capi_gpio_port_config bsp_button_gpio_cfg;
extern struct capi_gpio_port_config bsp_gpio2_cfg;
extern struct capi_gpio_pin bsp_led_red;
extern struct capi_gpio_pin bsp_led_green;
extern struct capi_gpio_pin bsp_led_blue;
extern struct capi_gpio_pin bsp_button1;
extern struct capi_gpio_pin bsp_button2;

#endif /* CONFIG_GPIO_MAXIM */

#endif /* BOARD_PARAMETERS_H */
