/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_mxc_gpio.h
 *   @brief  The one GPIO register name that differs between chips.
*******************************************************************************/
#ifndef MAXIM_MXC_GPIO_H
#define MAXIM_MXC_GPIO_H

#include "mxc_device.h"
#include "gpio.h"

/*
 * The MXC_GPIO_* API is the same on every supported chip. MSDK has no call
 * to read the direction of a pin, so the get_direction() ops read the
 * output-enable register. CMSIS names that field "outen" on most chips.
 * It is "out_en" on MAX32650, MAX32660 and MAX32665 (see gpio_regs.h in
 * CMSIS/Device/Maxim/<chip>/Include).
 *
 * The layout is the same as in platform/uart and platform/spi. The file
 * maxim_capi_gpio.c does not depend on the chip. Exactly one
 * maxim_mxc_gpio_<die>.c is built. Its name is the die of the MSDK
 * gpio_<die>.c. As for UART, MSDK uses gpio_ai85.c for AI parts, so the
 * die of MAX78000 is ai85.
 *
 *   field    die                                    chip
 *   out_en   me10, me11, me14                       MAX32650/32660/32665
 *   outen    me12, me15, me17, me18, me21, ai85     all the others
 */

/**
 * @brief Read the output-enable register of a port.
 * @param port - The GPIO port registers.
 * @return The register value. A set bit means that the pin is an output.
 */
uint32_t maxim_mxc_gpio_out_en(mxc_gpio_regs_t *port);

#endif /* MAXIM_MXC_GPIO_H */
