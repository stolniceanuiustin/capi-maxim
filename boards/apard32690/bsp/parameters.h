/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   parameters.h
 *   @brief  AD-APARD32690-SL board pins and CAPI configs.
 *           The console UART and the ADIN1110 SPI and reset pins come from the
 *           working no-OS wiring (no-OS/projects/apard32690/src/common/common_data.c).
 *           The ADI kit page has no pin table.
*******************************************************************************/
#ifndef BOARD_PARAMETERS_H
#define BOARD_PARAMETERS_H

#include "capi_uart.h"
#include "capi_gpio.h"
#include "capi_spi.h"

/* Console UART0 */
#define CONSOLE_UART_ID 0
#define CONSOLE_BAUD    115200

extern struct capi_uart_config bsp_uart_cfg;

#ifdef CONFIG_GPIO_MAXIM

/* ADIN1110 hardware reset, GPIO0 pin 15 */
#define ADIN1110_RST_PIN 15

extern struct capi_gpio_port_config bsp_gpio0_cfg;
extern struct capi_gpio_pin bsp_adin1110_rst;

#endif /* CONFIG_GPIO_MAXIM */

#ifdef CONFIG_SPI_MAXIM

/*
 * SPI4, connected to the on-board ADIN1110 (OA-TC6 transport).
 *
 * This is SPI4, not SPI3, although the no-OS common_data.c uses device_id 3.
 * The AD-APARD32690-SL Rev E schematic (page 3, MAX32690 sheet) labels pins
 * P1.0 to P1.3 "SPI_4A". Their nets are SPI4A_SS0, MOSI, MISO and SCLK to
 * the ADIN1110. SPI3 (P0.19 to P0.21, "SPI_3A") goes to the RISC-V debug
 * pins (RV_TCK, RV_TMS, RV_TDI). The no-OS value 3 is probably a bug that
 * nobody ran on hardware. On SPI3, every register read returned 0x00000000
 * during bring-up, because the MISO pin of SPI3 does not go to the ADIN1110.
 *
 * MXC_SPI_GET_SPI() is not inverted on the MAX32690 (CMSIS header), unlike
 * on the MAX32655. Identifier 4 selects SPI4.
 *
 * The chip select is the native SS0 line of SPI4, not a GPIO. The
 * bsp_spi4_extra struct in parameters.c requests one native CS line. The
 * application sets capi_spi_device.native_cs = 1 (bit 0) per transfer.
 * The VDDIOH setting for the pins is also in bsp_spi4_extra (3.3 V).
 */
#define SPI4_DEVICE_ID 4

extern struct capi_spi_config bsp_spi4_cfg;

#endif /* CONFIG_SPI_MAXIM */

#endif /* BOARD_PARAMETERS_H */
