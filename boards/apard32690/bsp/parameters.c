/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   parameters.c
 *   @brief  AD-APARD32690-SL board support data.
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

__attribute__((weak)) struct maxim_gpio_extra_config bsp_gpio0_extra = {
	.port = MXC_GPIO0,
};

__attribute__((weak)) struct capi_gpio_port_config bsp_gpio0_cfg = {
	.ops = &maxim_capi_gpio_ops,
	.num_pins = 32,
	.extra = &bsp_gpio0_extra,
};

__attribute__((weak)) struct capi_gpio_pin bsp_adin1110_rst = {
	.port_handle = NULL,
	.number = ADIN1110_RST_PIN,
};

#endif /* CONFIG_GPIO_MAXIM */

#ifdef CONFIG_SPI_MAXIM

#include "maxim_capi_spi.h"

/* The SPI4 pins are P1.0 (SS0) and P1.1 to P1.3 (MOSI, MISO, SCLK), all on
 * GPIO1. The ADIN1110 uses 3.3 V. The MSDK gpio_cfg_spi4 sets VDDIO (1.8 V),
 * and MXC_SPI_Init() ignores pins.vddioh on the MAX32690. Set VDDIOH here. */
__attribute__((weak)) struct maxim_spi_extra_config bsp_spi4_extra = {
	.num_native_cs = 1,
	.vddioh_port = MXC_GPIO1,
	.vddioh_pin_mask = MXC_GPIO_PIN_0 | MXC_GPIO_PIN_1 | MXC_GPIO_PIN_2 |
			   MXC_GPIO_PIN_3,
};

__attribute__((weak)) struct capi_spi_config bsp_spi4_cfg = {
	.ops = &maxim_capi_spi_ops,
	.identifier = SPI4_DEVICE_ID,
	.extra = &bsp_spi4_extra,
};

#endif /* CONFIG_SPI_MAXIM */
