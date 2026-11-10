/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_i2c_transaction.c
 *   @brief  Bounded polling I2C controller transaction.
*******************************************************************************/
#include "maxim_i2c_transaction.h"
#include "capi_time.h"
#include <errno.h>

/* RevA register layout (MAX32655 and compatible chips). Older I2C revisions
 * use the MSDK path. Their register names and sequence are different. */
#ifdef MXC_F_I2C_CTRL_MST_MODE

#define TRANSFER_POLLS 100000U
#define I2C_ERRORS (MXC_F_I2C_INTFL0_ARB_ERR | MXC_F_I2C_INTFL0_TO_ERR | \
	MXC_F_I2C_INTFL0_ADDR_NACK_ERR | MXC_F_I2C_INTFL0_DATA_ERR | \
	MXC_F_I2C_INTFL0_DNR_ERR | MXC_F_I2C_INTFL0_START_ERR | MXC_F_I2C_INTFL0_STOP_ERR)

/**
 * @brief Check for errors and use one unit of the wait budget.
 * @param i2c - The controller registers.
 * @param budget - The remaining polls.
 * @return 0 in case of success, -EIO on a bus error, -ETIMEDOUT at zero budget.
 *
 * Each poll uses the budget, also when the bus does not move. The bound does
 * not depend on the interrupt-driven uptime.
 */
static int poll_bus(mxc_i2c_regs_t *i2c, unsigned int *budget)
{
	if (i2c->intfl0 & I2C_ERRORS)
		return -EIO;
	if (!*budget)
		return -ETIMEDOUT;
	--*budget;
	capi_wait_us(1);
	return 0;
}

/**
 * @brief Run a synchronous I2C controller transaction with bounded waits.
 * @param req - The MSDK request.
 * @return 0 in case of success, -ENOTSUP for a 10-bit address, -EIO on a
 *         bus error or if the controller is not in controller mode,
 *         -ETIMEDOUT on a stalled transfer.
 */
int maxim_i2c_master_transaction(mxc_i2c_req_t *req)
{
	mxc_i2c_regs_t *i2c = req->i2c;
	unsigned int budget = TRANSFER_POLLS;
	unsigned int written = 0, read = 0;
	int ret;

	if (req->addr > 0x7f)
		return -ENOTSUP;
	if (!(i2c->ctrl & MXC_F_I2C_CTRL_MST_MODE))
		return -EIO;

	while (i2c->mstctrl & MXC_F_I2C_MSTCTRL_RESTART) {
		ret = poll_bus(i2c, &budget);
		if (ret)
			goto abort;
	}
	i2c->inten0 = 0;
	i2c->inten1 = 0;
	MXC_I2C_ClearFlags(i2c, ~0U, ~0U);
	i2c->txctrl0 |= MXC_F_I2C_TXCTRL0_FLUSH;
	i2c->rxctrl0 |= MXC_F_I2C_RXCTRL0_FLUSH;
	while ((i2c->txctrl0 & MXC_F_I2C_TXCTRL0_FLUSH) ||
	       (i2c->rxctrl0 & MXC_F_I2C_RXCTRL0_FLUSH)) {
		ret = poll_bus(i2c, &budget);
		if (ret)
			goto abort;
	}

	if (req->tx_len) {
		i2c->fifo = req->addr << 1;
		i2c->mstctrl |= MXC_F_I2C_MSTCTRL_START;
		while (written < req->tx_len) {
			written += MXC_I2C_WriteTXFIFO(i2c, req->tx_buf + written,
						    req->tx_len - written);
			ret = poll_bus(i2c, &budget);
			if (ret)
				goto abort;
		}
		/* Finish the write phase before the read. Do not mistake the write
		 * DONE for the end of an empty RX chunk. */
		i2c->mstctrl |= req->rx_len || req->restart ?
			MXC_F_I2C_MSTCTRL_RESTART : MXC_F_I2C_MSTCTRL_STOP;
		while (!(i2c->intfl0 & MXC_F_I2C_INTFL0_DONE)) {
			ret = poll_bus(i2c, &budget);
			if (ret)
				goto abort;
		}
	}

	while (read < req->rx_len) {
		unsigned int chunk = req->rx_len - read;
		unsigned int end;

		if (chunk > 256)
			chunk = 256;
		end = read + chunk;
		while (i2c->mstctrl & MXC_F_I2C_MSTCTRL_RESTART) {
			ret = poll_bus(i2c, &budget);
			if (ret)
				goto abort;
		}
		MXC_I2C_ClearFlags(i2c, MXC_F_I2C_INTFL0_DONE | MXC_F_I2C_INTFL0_RX_THD, 0);
		i2c->rxctrl1 = chunk & 0xff;
		i2c->fifo = (req->addr << 1) | 1;
		if (!req->tx_len && !read)
			i2c->mstctrl |= MXC_F_I2C_MSTCTRL_START;

		while (read < end) {
			/* Drain the RX FIFO below RX_THD and before DONE. The MSDK
			 * blocking loop can leave short reads in the FIFO. */
			read += MXC_I2C_ReadRXFIFO(i2c, req->rx_buf + read, end - read);
			ret = poll_bus(i2c, &budget);
			if (ret)
				goto abort;
		}
		i2c->mstctrl |= read < req->rx_len || req->restart ?
			MXC_F_I2C_MSTCTRL_RESTART : MXC_F_I2C_MSTCTRL_STOP;
		while (!(i2c->intfl0 & MXC_F_I2C_INTFL0_DONE)) {
			ret = poll_bus(i2c, &budget);
			if (ret)
				goto abort;
		}
	}
	ret = (i2c->intfl0 & I2C_ERRORS) ? -EIO : 0;
	if (ret)
		goto abort;
	MXC_I2C_ClearFlags(i2c, MXC_F_I2C_INTFL0_DONE, 0);
	return 0;

abort:
	/* Do not use the MSDK Stop(). Its wait has no bound. */
	i2c->mstctrl |= MXC_F_I2C_MSTCTRL_STOP;
	for (unsigned int n = 0; n < 1000 &&
	     (i2c->status & MXC_F_I2C_STATUS_BUSY); ++n)
		capi_wait_us(1);
	i2c->ctrl &= ~MXC_F_I2C_CTRL_EN;
	i2c->mstctrl = 0;
	i2c->ctrl |= MXC_F_I2C_CTRL_EN;
	MXC_I2C_ClearFlags(i2c, ~0U, ~0U);
	return ret;
}

#else
int maxim_i2c_master_transaction(mxc_i2c_req_t *req)
{
	return MXC_I2C_MasterTransaction(req) ? -EIO : 0;
}
#endif
