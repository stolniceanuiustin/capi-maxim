/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   parameters.h
 *   @brief  MAX32650FTHR board pins and CAPI configs.
 *           The console UART and the LED and button pins come from the MSDK board
 *           BSP Libraries/Boards/MAX32650/FTHR_APPS_A (Source/board.c, Include/board.h).
 *           This is the closest BSP that MSDK has for this board.
*******************************************************************************/
#ifndef BOARD_PARAMETERS_H
#define BOARD_PARAMETERS_H

#include "capi_uart.h"
#include "capi_gpio.h"

/* Console UART0, on the DAPLink virtual COM port */
#define CONSOLE_UART_ID 0
#define CONSOLE_BAUD    115200

extern struct capi_uart_config bsp_uart_cfg;

#ifdef CONFIG_GPIO_MAXIM

/* LEDs and buttons, all on the physical GPIO1 port. The port config is named
 * bsp_gpio0_cfg, the name an application can expect on every board. */
#define LED_RED_PIN   14
#define LED_GREEN_PIN 18

/* Buttons, same port as the LEDs (active low, on-board pull-ups) */
#define BUTTON1_PIN 19
#define BUTTON2_PIN 21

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
