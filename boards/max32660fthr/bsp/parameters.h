/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   parameters.h
 *   @brief  MAX32660FTHR board pins and CAPI configs.
 *           MSDK has no FTHR BSP for the MAX32660. The console UART and the LED and
 *           button pins come from the MAX32660/EvKit_V1 BSP (Source/board.c and
 *           Include/board.h). This is the closest BSP for the chip.
*******************************************************************************/
#ifndef BOARD_PARAMETERS_H
#define BOARD_PARAMETERS_H

#include "capi_uart.h"
#include "capi_gpio.h"

/* Console UART */
#define CONSOLE_UART_ID 1
#define CONSOLE_BAUD    115200

extern struct capi_uart_config bsp_uart_cfg;

#ifdef CONFIG_GPIO_MAXIM

/* LED, GPIO0 */
#define LED_RED_PIN 13

/* Button, GPIO0 (active low, on-board pull-up) */
#define BUTTON1_PIN 12

extern struct capi_gpio_port_config bsp_gpio0_cfg;
extern struct capi_gpio_pin bsp_led_red;
/* The board has 1 LED. bsp_led_green and bsp_led_blue are aliases of
 * bsp_led_red (same pin), so that an application written for a 3-LED board
 * still links. They are not more LEDs. */
extern struct capi_gpio_pin bsp_led_green;
extern struct capi_gpio_pin bsp_led_blue;
extern struct capi_gpio_pin bsp_button1;

#endif /* CONFIG_GPIO_MAXIM */

#endif /* BOARD_PARAMETERS_H */
