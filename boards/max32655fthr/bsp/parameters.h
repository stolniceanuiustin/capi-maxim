/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   parameters.h
 *   @brief  MAX32655FTHR board pins and CAPI configs.
 *           Pins come from the MAX32655FTHR datasheet (Figure 1 pinout and Figure 2
 *           top side). They match MSDK Libraries/Boards/MAX32655/FTHR_Apps_P1/Source/
 *           board.c. RGB LED: GPIO0 pins 18, 19 and 26. Buttons: GPIO0 pins 2 and 3.
 *           Console and DAPLink UART0: GPIO0 pins 0 and 1.
*******************************************************************************/
#ifndef BOARD_PARAMETERS_H
#define BOARD_PARAMETERS_H

#include "capi_uart.h"
#include "capi_gpio.h"
#include "capi_spi.h"
#include "capi_i2c.h"

/* Console UART0, on the DAPLink virtual COM port */
#define CONSOLE_UART_ID 0
#define CONSOLE_BAUD    115200

extern struct capi_uart_config bsp_uart_cfg;

#ifdef CONFIG_GPIO_MAXIM

/* RGB LED, GPIO0 */
#define LED_RED_PIN   18
#define LED_GREEN_PIN 19
#define LED_BLUE_PIN  26

/* Buttons, GPIO0 (active low, on-board pull-ups) */
#define BUTTON1_PIN 2
#define BUTTON2_PIN 3

extern struct capi_gpio_port_config bsp_gpio0_cfg;
extern struct capi_gpio_pin bsp_led_red;
extern struct capi_gpio_pin bsp_led_green;
extern struct capi_gpio_pin bsp_led_blue;
extern struct capi_gpio_pin bsp_button1;
extern struct capi_gpio_pin bsp_button2;

/* GPIO2 port. It has the P2_x pins of the J9 header (AIN0-AIN5, for example
 * P2_0 on J9 pin 5). Use them as a manual chip select or as other GPIO. An
 * application declares its own struct capi_gpio_pin on this port. */
extern struct capi_gpio_port_config bsp_gpio2_cfg;

#endif /* CONFIG_GPIO_MAXIM */

#ifdef CONFIG_SPI_MAXIM

/*
 * SPI1 (QSPI1 on the J9 header): SCK is P0_23 (J9 pin 11), MOSI is P0_21
 * (J9 pin 12) and MISO is P0_22 (J9 pin 13). These match
 * gpio_cfg_spi1_standard in MSDK PeriphDrivers/Source/SYS/pins_me17.c.
 * The config has no native chip select (extra is NULL). Eval boards on J9
 * use a GPIO chip select (see bsp_gpio2_cfg). capi-stm32 and capi-pico do
 * the same.
 *
 * The identifier is inverted: MXC_SPI_GET_SPI() in max32655.h maps 0 to
 * MXC_SPI1 and 1 to MXC_SPI0. Use identifier 0 for SPI1. Bench result:
 * identifier 1 used MXC_SPI0 (other pins, not connected) and read 0xFF.
 */
#define SPI1_DEVICE_ID 0

extern struct capi_spi_config bsp_spi1_cfg;

#endif /* CONFIG_SPI_MAXIM */

#ifdef CONFIG_I2C_MAXIM

/*
 * I2C2 (J7 header): SCL is P0_30 (J7 pin 11) and SDA is P0_31 (J7 pin 12),
 * from Table 2 of the datasheet. I2C1 (P0_16 and P0_17) connects to the
 * on-board MAX20303 PMIC and audio CODEC (Figure 2) and is not on a header.
 * I2C2 is the only general-purpose I2C bus.
 *
 * MXC_I2C_GET_I2C() in max32655.h is not inverted (unlike the SPI macro).
 * Identifier 2 selects I2C2.
 */
#define I2C2_DEVICE_ID 2

extern struct capi_i2c_config bsp_i2c2_cfg;

#endif /* CONFIG_I2C_MAXIM */

#endif /* BOARD_PARAMETERS_H */
