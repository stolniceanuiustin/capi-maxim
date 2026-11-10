/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_capi_gpio.c
 *   @brief  GPIO ops for CAPI on top of the MSDK PeriphDrivers.
*******************************************************************************/

/* This file does not depend on the chip. The output-enable register name is
 * the only difference between chips. maxim_mxc_gpio.h hides it. */

#include "maxim_capi_gpio.h"
#include "maxim_mxc_gpio.h"
#include "mxc_device.h"
#include "capi_alloc.h"
#include <errno.h>

/* Private data in capi_gpio_port_handle->priv */
struct maxim_gpio_priv {
	mxc_gpio_regs_t *port;
};

/**
 * @brief Set the function and pad of the pins in a mask.
 * @param port - The GPIO port registers.
 * @param mask - The pins to configure.
 * @param func - The pin function.
 * @param pad - The pull setting.
 */
static void maxim_gpio_config_mask(mxc_gpio_regs_t *port, uint32_t mask,
				   mxc_gpio_func_t func, mxc_gpio_pad_t pad)
{
	/* Use VDDIOH, not VDDIO, for every pin that talks to an external device.
	 * Bench result (MAX32655FTHR and an ADXL355 board): a GPIO2 chip select
	 * on VDDIO and SPI pins on VDDIOH caused a repeatable single-bit read
	 * error. The CS register readback was correct. The device did not
	 * recognize the VDDIO level. MSDK board.c uses VDDIO only for LEDs and
	 * buttons. */
	mxc_gpio_cfg_t cfg = {
		.port = port,
		.mask = mask,
		.func = func,
		.pad = pad,
		.vssel = MXC_GPIO_VSSEL_VDDIOH,
		.drvstr = MXC_GPIO_DRVSTR_0,
	};

	MXC_GPIO_Config(&cfg);
}

static int maxim_capi_gpio_port_init(struct capi_gpio_port_handle **handle,
				     const struct capi_gpio_port_config *config)
{
	struct capi_gpio_port_handle *gpio_handle;
	struct maxim_gpio_priv *priv;
	struct maxim_gpio_extra_config *extra;

	if (!handle || !config || !config->extra)
		return -EINVAL;

	extra = (struct maxim_gpio_extra_config *)config->extra;
	if (!extra->port)
		return -EINVAL;

	MXC_GPIO_Init(1U << MXC_GPIO_GET_IDX(extra->port));

	if (*handle == NULL) {
		gpio_handle = (struct capi_gpio_port_handle *)capi_calloc(1,
				sizeof(*gpio_handle));
		if (!gpio_handle)
			return -ENOMEM;

		priv = (struct maxim_gpio_priv *)capi_calloc(1, sizeof(*priv));
		if (!priv) {
			capi_free(gpio_handle);
			return -ENOMEM;
		}

		gpio_handle->priv = priv;
		gpio_handle->init_allocated = true;
	} else {
		gpio_handle = *handle;
		gpio_handle->init_allocated = false;

		if (!gpio_handle->priv)
			return -EINVAL;

		priv = gpio_handle->priv;
	}

	gpio_handle->ops = config->ops;
	priv->port = extra->port;

	*handle = gpio_handle;

	return 0;
}

static int maxim_capi_gpio_port_deinit(struct capi_gpio_port_handle **handle)
{
	struct capi_gpio_port_handle *gpio_handle;

	if (!handle || !*handle)
		return -EINVAL;

	gpio_handle = *handle;

	if (gpio_handle->init_allocated) {
		capi_free(gpio_handle->priv);
		capi_free(gpio_handle);
		*handle = NULL;
	}

	return 0;
}

static int maxim_capi_gpio_port_set_direction(struct capi_gpio_port_handle *handle,
					      uint64_t direction_bitmask)
{
	struct maxim_gpio_priv *priv;
	unsigned int i;

	if (!handle || !handle->priv)
		return -EINVAL;

	priv = handle->priv;

	for (i = 0; i < 32; i++) {
		uint32_t mask = (1U << i);

		if (direction_bitmask & (1ULL << i))
			maxim_gpio_config_mask(priv->port, mask, MXC_GPIO_FUNC_IN, MXC_GPIO_PAD_NONE);
		else
			maxim_gpio_config_mask(priv->port, mask, MXC_GPIO_FUNC_OUT, MXC_GPIO_PAD_NONE);
	}

	return 0;
}

static int maxim_capi_gpio_port_get_direction(struct capi_gpio_port_handle *handle,
					      uint64_t *direction_bitmask)
{
	struct maxim_gpio_priv *priv;

	if (!handle || !handle->priv || !direction_bitmask)
		return -EINVAL;

	priv = handle->priv;
	/* The en0, en1 and en2 registers select GPIO or alternate function.
	 * A GPIO pin (en=1) with its output-enable bit clear is an input. */
	*direction_bitmask = (uint64_t)(~maxim_mxc_gpio_out_en(priv->port));

	return 0;
}

static int maxim_capi_gpio_port_set_value(struct capi_gpio_port_handle *handle,
					  uint64_t value_bitmask)
{
	struct maxim_gpio_priv *priv;

	if (!handle || !handle->priv)
		return -EINVAL;

	priv = handle->priv;
	MXC_GPIO_OutPut(priv->port, 0xFFFFFFFF, (uint32_t)value_bitmask);

	return 0;
}

static int maxim_capi_gpio_port_get_value(struct capi_gpio_port_handle *handle,
					  uint64_t *value_bitmask)
{
	struct maxim_gpio_priv *priv;

	if (!handle || !handle->priv || !value_bitmask)
		return -EINVAL;

	priv = handle->priv;
	*value_bitmask = (uint64_t)priv->port->in;

	return 0;
}

static int maxim_capi_gpio_port_set_raw_value(struct capi_gpio_port_handle *handle,
					      uint64_t value_bitmask)
{
	return maxim_capi_gpio_port_set_value(handle, value_bitmask);
}

static int maxim_capi_gpio_port_get_raw_value(struct capi_gpio_port_handle *handle,
					      uint64_t *value_bitmask)
{
	return maxim_capi_gpio_port_get_value(handle, value_bitmask);
}

static int maxim_capi_gpio_port_toggle(struct capi_gpio_port_handle *handle,
				       uint64_t pins_bitmask)
{
	struct maxim_gpio_priv *priv;

	if (!handle || !handle->priv)
		return -EINVAL;

	priv = handle->priv;
	MXC_GPIO_OutToggle(priv->port, (uint32_t)pins_bitmask);

	return 0;
}

static int maxim_capi_gpio_pin_set_direction(struct capi_gpio_pin *pin,
					     uint8_t direction)
{
	struct maxim_gpio_priv *priv;
	mxc_gpio_pad_t pad;

	if (!pin || !pin->port_handle || !pin->port_handle->priv)
		return -EINVAL;

	priv = pin->port_handle->priv;
	/* An input has no pull (PAD_NONE). A board that needs a pull, for
	 * example for a button, sets it in its own pin flags. */
	pad = MXC_GPIO_PAD_NONE;

	maxim_gpio_config_mask(priv->port, 1U << pin->number,
			       direction == CAPI_GPIO_INPUT ? MXC_GPIO_FUNC_IN : MXC_GPIO_FUNC_OUT,
			       pad);

	return 0;
}

static int maxim_capi_gpio_pin_get_direction(struct capi_gpio_pin *pin,
					     uint8_t *direction)
{
	struct maxim_gpio_priv *priv;

	if (!pin || !pin->port_handle || !pin->port_handle->priv || !direction)
		return -EINVAL;

	priv = pin->port_handle->priv;

	if (maxim_mxc_gpio_out_en(priv->port) & (1U << pin->number))
		*direction = CAPI_GPIO_OUTPUT;
	else
		*direction = CAPI_GPIO_INPUT;

	return 0;
}

static int maxim_capi_gpio_pin_set_value(struct capi_gpio_pin *pin,
					 uint8_t value)
{
	struct maxim_gpio_priv *priv;

	if (!pin || !pin->port_handle || !pin->port_handle->priv)
		return -EINVAL;

	priv = pin->port_handle->priv;

	if (value == CAPI_GPIO_HIGH)
		MXC_GPIO_OutSet(priv->port, 1U << pin->number);
	else
		MXC_GPIO_OutClr(priv->port, 1U << pin->number);

	return 0;
}

static int maxim_capi_gpio_pin_get_value(struct capi_gpio_pin *pin,
					 uint8_t *value)
{
	struct maxim_gpio_priv *priv;

	if (!pin || !pin->port_handle || !pin->port_handle->priv || !value)
		return -EINVAL;

	priv = pin->port_handle->priv;
	*value = (priv->port->in & (1U << pin->number)) ? CAPI_GPIO_HIGH : CAPI_GPIO_LOW;

	return 0;
}

static int maxim_capi_gpio_pin_set_raw_value(struct capi_gpio_pin *pin,
					     uint8_t value)
{
	return maxim_capi_gpio_pin_set_value(pin, value);
}

static int maxim_capi_gpio_pin_get_raw_value(struct capi_gpio_pin *pin,
					     uint8_t *value)
{
	return maxim_capi_gpio_pin_get_value(pin, value);
}

static int maxim_capi_gpio_pin_toggle(struct capi_gpio_pin *pin)
{
	struct maxim_gpio_priv *priv;

	if (!pin || !pin->port_handle || !pin->port_handle->priv)
		return -EINVAL;

	priv = pin->port_handle->priv;
	MXC_GPIO_OutToggle(priv->port, 1U << pin->number);

	return 0;
}

const struct capi_gpio_ops maxim_capi_gpio_ops = {
	.port_init = maxim_capi_gpio_port_init,
	.port_deinit = maxim_capi_gpio_port_deinit,
	.port_set_direction = maxim_capi_gpio_port_set_direction,
	.port_get_direction = maxim_capi_gpio_port_get_direction,
	.port_set_value = maxim_capi_gpio_port_set_value,
	.port_get_value = maxim_capi_gpio_port_get_value,
	.port_set_raw_value = maxim_capi_gpio_port_set_raw_value,
	.port_get_raw_value = maxim_capi_gpio_port_get_raw_value,
	.port_toggle = maxim_capi_gpio_port_toggle,
	.pin_set_direction = maxim_capi_gpio_pin_set_direction,
	.pin_get_direction = maxim_capi_gpio_pin_get_direction,
	.pin_set_value = maxim_capi_gpio_pin_set_value,
	.pin_get_value = maxim_capi_gpio_pin_get_value,
	.pin_set_raw_value = maxim_capi_gpio_pin_set_raw_value,
	.pin_get_raw_value = maxim_capi_gpio_pin_get_raw_value,
	.pin_toggle = maxim_capi_gpio_pin_toggle,
};
