/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   parameters.h
 *   @brief  MAX32670EVKIT board pins and CAPI configs.
 *           The console UART and the LED and button pins come from the MSDK board BSP
 *           Libraries/Boards/MAX32670/EvKit_V1 (Source/board.c and Include/board.h).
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

/* LEDs, GPIO0 */
#define LED_RED_PIN   22
#define LED_GREEN_PIN 23

/* Buttons, GPIO0 (active low, on-board pull-ups) */
#define BUTTON1_PIN 21
#define BUTTON2_PIN 20

extern struct capi_gpio_port_config bsp_gpio0_cfg;
extern struct capi_gpio_pin bsp_led_red;
extern struct capi_gpio_pin bsp_led_green;
/* The board has 2 LEDs and no blue LED. bsp_led_blue is an alias of
 * bsp_led_green (same pin), so that an application written for a 3-LED
 * board still links. It is not a third LED. */
extern struct capi_gpio_pin bsp_led_blue;
extern struct capi_gpio_pin bsp_button1;
extern struct capi_gpio_pin bsp_button2;

#endif /* CONFIG_GPIO_MAXIM */

#endif /* BOARD_PARAMETERS_H */
