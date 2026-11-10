/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   parameters.h
 *   @brief  MAX32666FTHR board pins and CAPI configs.
 *           MSDK has no MAX32666 device. It uses the MAX32665 core and peripherals.
 *           This board builds with TARGET=max32665, as in the no-OS board_configs/maxim.
 *           The console UART and the LED and button pins come from the MAX32665/FTHR2
 *           BSP (Source/board.c and Include/board.h).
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

/* RGB LED, GPIO0 */
#define LED_RED_PIN   29
#define LED_GREEN_PIN 30
#define LED_BLUE_PIN  31

/* Buttons, GPIO0 (active low, on-board pull-ups) */
#define BUTTON1_PIN 24
#define BUTTON2_PIN 28

extern struct capi_gpio_port_config bsp_gpio0_cfg;
extern struct capi_gpio_pin bsp_led_red;
extern struct capi_gpio_pin bsp_led_green;
extern struct capi_gpio_pin bsp_led_blue;
extern struct capi_gpio_pin bsp_button1;
extern struct capi_gpio_pin bsp_button2;

#endif /* CONFIG_GPIO_MAXIM */

#endif /* BOARD_PARAMETERS_H */
