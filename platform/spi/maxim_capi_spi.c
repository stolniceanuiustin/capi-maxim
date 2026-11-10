/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_capi_spi.c
 *   @brief  SPI ops for CAPI on top of the MSDK PeriphDrivers.
*******************************************************************************/

/* This file does not depend on the chip. maxim_mxc_spi.h has the MXC_SPI_Init()
 * call that differs between chips.
 *
 * The code comes from drivers/platform/maxim/max32655/maxim_spi.c in no-OS.
 * Only the blocking MXC_SPI_MasterTransaction() path remains. The DMA and
 * asynchronous transfers are not implemented. read_command uses the same
 * path as transceive. MXC_SPI_MasterTransaction() sends txLen bytes and then
 * reads rxLen bytes in one chip select frame. */

#include "maxim_capi_spi.h"
#include "maxim_mxc_spi.h"
#include "capi_gpio.h"
#include "capi_alloc.h"
#include <errno.h>

/* A controller has at most 3 native SS lines (SS0, SS1, SS2) */
#define MAXIM_SPI_MAX_NATIVE_CS 3

struct maxim_spi_priv {
	mxc_spi_regs_t *spi;
	enum capi_spi_mode configured_mode;
	uint32_t configured_speed_hz;
	bool configured;
};

/**
 * @brief Set the SPI mode and the clock of the controller.
 * @param priv - The controller data.
 * @param mode - The SPI mode.
 * @param speed_hz - The clock in Hz. Zero keeps the current clock.
 * @return 0 in case of success, negative errno otherwise.
 */
static int maxim_spi_apply_format(struct maxim_spi_priv *priv,
				  enum capi_spi_mode mode, uint32_t speed_hz)
{
	mxc_spi_mode_t mxc_mode;
	int ret;

	switch (mode) {
	case CAPI_SPI_MODE_0:
		mxc_mode = SPI_MODE_0;
		break;
	case CAPI_SPI_MODE_1:
		mxc_mode = SPI_MODE_1;
		break;
	case CAPI_SPI_MODE_2:
		mxc_mode = SPI_MODE_2;
		break;
	case CAPI_SPI_MODE_3:
		mxc_mode = SPI_MODE_3;
		break;
	default:
		return -EINVAL;
	}

	ret = MXC_SPI_SetMode(priv->spi, mxc_mode);
	if (ret)
		return -EIO;

	if (speed_hz) {
		ret = MXC_SPI_SetFrequency(priv->spi, speed_hz);
		if (ret < 0)
			return -EIO;
	}

	priv->configured_mode = mode;
	priv->configured_speed_hz = speed_hz;
	priv->configured = true;

	return 0;
}

static int maxim_capi_spi_init(struct capi_spi_controller_handle **handle,
			       const struct capi_spi_config *config)
{
	struct capi_spi_controller_handle *spi_handle;
	struct maxim_spi_priv *priv;
	struct maxim_spi_extra_config *extra;
	uint32_t num_slaves;
	int ret;

	if (!handle || !config)
		return -EINVAL;

	extra = (struct maxim_spi_extra_config *)config->extra;
	num_slaves = extra ? extra->num_native_cs : 0;
	if (num_slaves > MAXIM_SPI_MAX_NATIVE_CS)
		return -EINVAL;

	if (*handle == NULL) {
		spi_handle = (struct capi_spi_controller_handle *)capi_calloc(1,
				sizeof(*spi_handle));
		if (!spi_handle)
			return -ENOMEM;

		priv = (struct maxim_spi_priv *)capi_calloc(1, sizeof(*priv));
		if (!priv) {
			capi_free(spi_handle);
			return -ENOMEM;
		}

		spi_handle->priv = priv;
		spi_handle->init_allocated = true;
	} else {
		spi_handle = *handle;
		spi_handle->init_allocated = false;

		if (!spi_handle->priv)
			return -EINVAL;

		priv = spi_handle->priv;
	}

	spi_handle->ops = config->ops;

	priv->spi = MXC_SPI_GET_SPI(config->identifier);
	if (!priv->spi) {
		if (spi_handle->init_allocated) {
			capi_free(priv);
			capi_free(spi_handle);
		}
		return -EINVAL;
	}

	ret = maxim_mxc_spi_init(priv->spi, num_slaves,
				 config->clk_freq_hz ? config->clk_freq_hz : 1000000);
	if (ret < 0) {
		if (spi_handle->init_allocated) {
			capi_free(priv);
			capi_free(spi_handle);
		}
		return -EIO;
	}

	/* MXC_SPI_Init() enables hardware SS control even when num_slaves is 0.
	 * With GPIO chip select, turn it off. This is the MSDK method for manual
	 * chip select. A bench test showed no difference with and without it. */
	if (num_slaves == 0)
		MXC_SPI_HWSSControl(priv->spi, 0);

	/* Set the I/O supply again for boards that ask for it. Some chips
	 * (MAX32690) ignore pins.vddioh in MXC_SPI_Init(). See
	 * maxim_spi_extra_config.vddioh_port. */
	if (extra && extra->vddioh_port)
		MXC_GPIO_SetVSSEL(extra->vddioh_port, MXC_GPIO_VSSEL_VDDIOH,
				  extra->vddioh_pin_mask);

	ret = MXC_SPI_SetWidth(priv->spi, SPI_WIDTH_STANDARD);
	if (!ret)
		ret = MXC_SPI_SetDataSize(priv->spi, 8);
	if (ret) {
		MXC_SPI_Shutdown(priv->spi);
		if (spi_handle->init_allocated) {
			capi_free(priv);
			capi_free(spi_handle);
		}
		return -EIO;
	}

	maxim_spi_apply_format(priv, CAPI_SPI_MODE_0, config->clk_freq_hz);

	*handle = spi_handle;

	return 0;
}

static int maxim_capi_spi_deinit(struct capi_spi_controller_handle *handle)
{
	struct maxim_spi_priv *priv;

	if (!handle)
		return -EINVAL;

	priv = handle->priv;

	if (priv && priv->spi)
		MXC_SPI_Shutdown(priv->spi);

	if (handle->init_allocated) {
		capi_free(priv);
		capi_free(handle);
	}

	return 0;
}

/**
 * @brief Run one transfer. Apply the mode, assert CS, transfer, release CS.
 * @param device - The SPI device.
 * @param transfer - The transfer buffers.
 * @return 0 in case of success, negative errno otherwise.
 */
static int maxim_spi_do_transfer(struct capi_spi_device *device,
				 struct capi_spi_transfer *transfer)
{
	struct maxim_spi_priv *priv;
	mxc_spi_req_t req = { 0 };
	unsigned int i;
	int ret;

	if (!device || !device->controller || !device->controller->priv || !transfer)
		return -EINVAL;

	if (!transfer->tx_buf && !transfer->rx_buf)
		return -EINVAL;

	priv = device->controller->priv;

	if (!priv->configured || priv->configured_mode != device->mode ||
	    (device->max_speed_hz && priv->configured_speed_hz != device->max_speed_hz)) {
		ret = maxim_spi_apply_format(priv, device->mode, device->max_speed_hz);
		if (ret)
			return ret;
	}

	if (device->cs_gpio)
		capi_gpio_pin_set_raw_value(device->cs_gpio, CAPI_GPIO_LOW);

	req.spi = priv->spi;
	/* device->native_cs selects an SS line only if the controller init had
	 * num_native_cs > 0. Otherwise no SS pin is muxed, and ssIdx and
	 * ssDeassert have no effect. Then cs_gpio controls the chip select, as in
	 * capi-stm32 and capi-pico. */
	req.ssIdx = 0;
	for (i = 0; i < MAXIM_SPI_MAX_NATIVE_CS; i++) {
		if (device->native_cs & (1U << i)) {
			req.ssIdx = (int)i;
			break;
		}
	}
	req.ssDeassert = 1;
	req.txData = (uint8_t *)transfer->tx_buf;
	req.rxData = transfer->rx_buf;
	req.txLen = transfer->tx_buf ? transfer->tx_size : 0;
	req.rxLen = transfer->rx_buf ? transfer->rx_size : 0;

	ret = MXC_SPI_MasterTransaction(&req);

	if (device->cs_gpio)
		capi_gpio_pin_set_raw_value(device->cs_gpio, CAPI_GPIO_HIGH);

	return ret < 0 ? -EIO : 0;
}

static int maxim_capi_spi_transceive(struct capi_spi_device *device,
				     struct capi_spi_transfer *transfer)
{
	return maxim_spi_do_transfer(device, transfer);
}

static int maxim_capi_spi_read_command(struct capi_spi_device *device,
				       struct capi_spi_transfer *transfer)
{
	return maxim_spi_do_transfer(device, transfer);
}

static int maxim_capi_spi_set_cs(struct capi_spi_device *device,
				 enum capi_spi_cs_control cs)
{
	if (!device)
		return -EINVAL;

	if (!device->cs_gpio)
		return 0;

	switch (cs) {
	case CAPI_SPI_CS_MANUAL_ASSERT:
		capi_gpio_pin_set_raw_value(device->cs_gpio, CAPI_GPIO_LOW);
		break;
	case CAPI_SPI_CS_MANUAL_DEASSERT:
		capi_gpio_pin_set_raw_value(device->cs_gpio, CAPI_GPIO_HIGH);
		break;
	case CAPI_SPI_CS_AUTO:
	default:
		break;
	}

	return 0;
}

const struct capi_spi_ops maxim_capi_spi_ops = {
	.init = maxim_capi_spi_init,
	.deinit = maxim_capi_spi_deinit,
	.transceive = maxim_capi_spi_transceive,
	.transceive_async = NULL,
	.read_command = maxim_capi_spi_read_command,
	.read_command_async = NULL,
	.abort_async = NULL,
	.register_callback = NULL,
	.set_cs = maxim_capi_spi_set_cs,
	.isr = NULL,
};
