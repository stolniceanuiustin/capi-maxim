/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_capi_i2c.c
 *   @brief  I2C ops for CAPI on top of the MSDK PeriphDrivers.
*******************************************************************************/

/* A register read combines the sub-address write and the data read.
 * A register write sends the sub-address and the payload in one write phase.
 * The RevA transfer engine is in maxim_i2c_transaction.c. Older peripheral
 * revisions use the MSDK transaction API. MXC_I2C_Init() sets the pins and
 * the clock. The application sets the board voltage after init. */

#include "maxim_capi_i2c.h"
#include "maxim_i2c_transaction.h"
#include "capi_alloc.h"
#include "capi_time.h"
#include <errno.h>
#include <limits.h>
#include <string.h>

struct maxim_i2c_priv {
	mxc_i2c_regs_t *i2c;
};

static int maxim_capi_i2c_init(struct capi_i2c_controller_handle **handle,
			       const struct capi_i2c_config *config)
{
	struct capi_i2c_controller_handle *i2c_handle;
	struct maxim_i2c_priv *priv;
	uint32_t freq;
	int ret;

	if (!handle || !config)
		return -EINVAL;

	if (*handle == NULL) {
		i2c_handle = (struct capi_i2c_controller_handle *)capi_calloc(1,
				sizeof(*i2c_handle));
		if (!i2c_handle)
			return -ENOMEM;

		priv = (struct maxim_i2c_priv *)capi_calloc(1, sizeof(*priv));
		if (!priv) {
			capi_free(i2c_handle);
			return -ENOMEM;
		}

		i2c_handle->priv = priv;
		i2c_handle->init_allocated = true;
	} else {
		i2c_handle = *handle;
		i2c_handle->init_allocated = false;

		if (!i2c_handle->priv)
			return -EINVAL;

		priv = i2c_handle->priv;
	}

	i2c_handle->ops = config->ops;

	priv->i2c = MXC_I2C_GET_I2C(config->identifier);
	if (!priv->i2c) {
		if (i2c_handle->init_allocated) {
			capi_free(priv);
			capi_free(i2c_handle);
		}
		return -EINVAL;
	}

	ret = MXC_I2C_Init(priv->i2c, 1, 0);
	if (ret != 0) {
		if (i2c_handle->init_allocated) {
			capi_free(priv);
			capi_free(i2c_handle);
		}
		return -EIO;
	}

	freq = config->clk_freq_hz ? config->clk_freq_hz : 100000;
	ret = MXC_I2C_SetFrequency(priv->i2c, freq);
	if (ret < 0) {
		MXC_I2C_Shutdown(priv->i2c);
		if (i2c_handle->init_allocated) {
			capi_free(priv);
			capi_free(i2c_handle);
		}
		return -EIO;
	}

	*handle = i2c_handle;

	return 0;
}

static int maxim_capi_i2c_deinit(struct capi_i2c_controller_handle *handle)
{
	struct maxim_i2c_priv *priv;

	if (!handle)
		return -EINVAL;

	priv = handle->priv;

	if (priv && priv->i2c)
		MXC_I2C_Shutdown(priv->i2c);

	if (handle->init_allocated) {
		capi_free(priv);
		capi_free(handle);
	}

	return 0;
}

/**
 * @brief Run one transaction and wait until the bus is idle.
 * @param req - The MSDK request.
 * @return 0 in case of success, negative errno otherwise.
 *
 * The MSDK DONE flag can come before the STOP condition. A request that
 * starts during a pending STOP can lose its START. The RX wait then never
 * ends. On the MAX32655 the STOP bit clears before BUSY, so check both.
 * Then wait for the standard-mode bus-free time.
 */
static int maxim_i2c_transaction(mxc_i2c_req_t *req)
{
	int ret = maxim_i2c_master_transaction(req);

	if (ret)
		return ret;

#ifdef MXC_F_I2C_CTRL_MST_MODE
	if (!req->restart) {
		unsigned int remaining = 1000;

		while ((req->i2c->mstctrl & MXC_F_I2C_MSTCTRL_STOP) ||
		       (req->i2c->status & MXC_F_I2C_STATUS_BUSY)) {
			if (!remaining--)
				return -ETIMEDOUT;
			capi_wait_us(1);
		}
		capi_wait_us(5);
	}
#endif
	return 0;
}

static int maxim_capi_i2c_transmit(struct capi_i2c_device *device,
				   struct capi_i2c_transfer *transfer)
{
	struct maxim_i2c_priv *priv;
	mxc_i2c_req_t req = { 0 };
	uint8_t *buf = NULL;
	size_t prefix;
	int ret;

	if (!device || !device->controller || !device->controller->priv || !transfer)
		return -EINVAL;

	if (!transfer->buf && transfer->len)
		return -EINVAL;

	priv = device->controller->priv;

	/* Send the sub-address and the payload in one write phase */
	prefix = transfer->sub_address_len;

	if ((prefix && !transfer->sub_address) ||
	    prefix > INT_MAX || transfer->len > INT_MAX - prefix)
		return -EINVAL;
	if (!prefix && !transfer->len)
		return 0;

	req.i2c = priv->i2c;
	req.addr = transfer->target_addr;
	req.tx_buf = transfer->buf;
	req.tx_len = transfer->len;
	req.restart = transfer->no_stop ? 1 : 0;
	if (prefix) {
		buf = capi_malloc(prefix + transfer->len);
		if (!buf)
			return -ENOMEM;
		memcpy(buf, transfer->sub_address, prefix);
		if (transfer->len)
			memcpy(buf + prefix, transfer->buf, transfer->len);
		req.tx_buf = buf;
		req.tx_len += prefix;
	}

	ret = maxim_i2c_transaction(&req);
	capi_free(buf);

	return ret;
}

static int maxim_capi_i2c_receive(struct capi_i2c_device *device,
				  struct capi_i2c_transfer *transfer)
{
	struct maxim_i2c_priv *priv;
	mxc_i2c_req_t req = { 0 };
	int ret;

	if (!device || !device->controller || !device->controller->priv || !transfer)
		return -EINVAL;

	if (!transfer->buf && transfer->len)
		return -EINVAL;

	priv = device->controller->priv;

	req.i2c = priv->i2c;
	req.addr = transfer->target_addr;
	req.rx_buf = transfer->buf;
	req.rx_len = transfer->len;
	req.restart = transfer->no_stop ? 1 : 0;

	if (transfer->sub_address && transfer->sub_address_len > 0) {
		req.tx_buf = transfer->sub_address;
		req.tx_len = transfer->sub_address_len;
	} else {
		req.tx_buf = NULL;
		req.tx_len = 0;
	}

	if (!req.tx_len && !req.rx_len)
		return 0;

	ret = maxim_i2c_transaction(&req);

	return ret;
}

const struct capi_i2c_ops maxim_capi_i2c_ops = {
	.init = maxim_capi_i2c_init,
	.deinit = maxim_capi_i2c_deinit,
	.transmit = maxim_capi_i2c_transmit,
	.receive = maxim_capi_i2c_receive,
	.register_callback = NULL,
	.configure_bus_speed = NULL,
	.transmit_async = NULL,
	.receive_async = NULL,
	.recover_bus = NULL,
	.register_target = NULL,
	.unregister_target = NULL,
	.isr = NULL,
};
