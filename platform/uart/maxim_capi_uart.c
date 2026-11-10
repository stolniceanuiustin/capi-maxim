/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_capi_uart.c
 *   @brief  UART ops for CAPI on top of the MSDK PeriphDrivers.
*******************************************************************************/

/* This file does not depend on the chip. maxim_mxc_uart.h has the MSDK calls
 * that differ between chips. The die file maxim_mxc_uart_<die>.c implements them.
 * To add a chip, add sdk/chips/<chip>.cmake. Do not copy this file.
 *
 * Only the blocking transfers work. The 9-bit, flow-control, asynchronous
 * and IRQ ops return -ENOTSUP. The MSDK asynchronous API needs IRQ wiring
 * that is not in this package yet. */

#include "maxim_capi_uart.h"
#include "maxim_mxc_uart.h"
#include "capi_alloc.h"
#include <errno.h>

struct maxim_uart_priv {
	mxc_uart_regs_t *uart;
};

static struct capi_uart_handle *uart_stdio_handle;

static int maxim_capi_uart_init(struct capi_uart_handle **handle,
				const struct capi_uart_config *config)
{
	struct capi_uart_handle *uart_handle;
	struct maxim_uart_priv *priv;
	mxc_uart_regs_t *uart;
	uint32_t baud = 115200;
	int ret;

	if (!handle || !config)
		return -EINVAL;

	uart = MXC_UART_GET_UART(config->identifier);
	if (!uart)
		return -EINVAL;

	if (config->line_config)
		baud = config->line_config->baudrate;

	ret = maxim_mxc_uart_init(uart, baud);
	if (ret != E_NO_ERROR)
		return ret;

	if (config->line_config) {
		static const int data_bits_map[] = { 8, 7, 6, 5 };

		MXC_UART_SetDataSize(uart, data_bits_map[config->line_config->size]);

		switch (config->line_config->stop_bits) {
		case CAPI_UART_STOP_2_BIT:
			MXC_UART_SetStopBits(uart, MXC_UART_STOP_2);
			break;
		default:
			MXC_UART_SetStopBits(uart, MXC_UART_STOP_1);
			break;
		}

		switch (config->line_config->parity) {
		case CAPI_UART_PARITY_ODD:
			MXC_UART_SetParity(uart, MXC_UART_PARITY_ODD_0);
			break;
		case CAPI_UART_PARITY_EVEN:
			MXC_UART_SetParity(uart, MXC_UART_PARITY_EVEN_0);
			break;
		default:
			MXC_UART_SetParity(uart, MXC_UART_PARITY_DISABLE);
			break;
		}
	}

	if (*handle == NULL) {
		uart_handle = (struct capi_uart_handle *)capi_calloc(1, sizeof(*uart_handle));
		if (!uart_handle)
			return -ENOMEM;

		priv = (struct maxim_uart_priv *)capi_calloc(1, sizeof(*priv));
		if (!priv) {
			capi_free(uart_handle);
			return -ENOMEM;
		}

		uart_handle->priv = priv;
		uart_handle->init_allocated = true;
	} else {
		uart_handle = *handle;
		uart_handle->init_allocated = false;

		if (!uart_handle->priv)
			return -EINVAL;

		priv = uart_handle->priv;
	}

	uart_handle->ops = config->ops;
	priv->uart = uart;

	*handle = uart_handle;

	return 0;
}

static int maxim_capi_uart_deinit(struct capi_uart_handle *handle)
{
	struct maxim_uart_priv *priv;

	if (!handle)
		return -EINVAL;

	priv = handle->priv;
	if (priv)
		MXC_UART_Shutdown(priv->uart);

	if (handle->init_allocated) {
		capi_free(priv);
		capi_free(handle);
	}

	return 0;
}

static int maxim_capi_uart_get_line_config(struct capi_uart_handle *handle,
					   struct capi_uart_line_config *line_config)
{
	if (!handle || !handle->priv || !line_config)
		return -EINVAL;

	/* MSDK cannot read back the line config. Report only the address mode. */
	line_config->address_mode = CAPI_UART_ADDRESS_MODE_DISABLED;

	return 0;
}

static int maxim_capi_uart_set_line_config(struct capi_uart_handle *handle,
					   struct capi_uart_line_config *line_config)
{
	struct maxim_uart_priv *priv;
	static const int data_bits_map[] = { 8, 7, 6, 5 };

	if (!handle || !handle->priv || !line_config)
		return -EINVAL;

	priv = handle->priv;

	maxim_mxc_uart_set_baud(priv->uart, line_config->baudrate);
	MXC_UART_SetDataSize(priv->uart, data_bits_map[line_config->size]);
	MXC_UART_SetStopBits(priv->uart,
			     line_config->stop_bits == CAPI_UART_STOP_2_BIT ?
			     MXC_UART_STOP_2 : MXC_UART_STOP_1);

	switch (line_config->parity) {
	case CAPI_UART_PARITY_ODD:
		MXC_UART_SetParity(priv->uart, MXC_UART_PARITY_ODD_0);
		break;
	case CAPI_UART_PARITY_EVEN:
		MXC_UART_SetParity(priv->uart, MXC_UART_PARITY_EVEN_0);
		break;
	default:
		MXC_UART_SetParity(priv->uart, MXC_UART_PARITY_DISABLE);
		break;
	}

	return 0;
}

static int maxim_capi_uart_enable_fifo(struct capi_uart_handle *handle, bool enable)
{
	(void)handle;
	(void)enable;
	/* MXC_UART_Init() always enables the FIFOs */
	return 0;
}

static int maxim_capi_uart_flush_tx_fifo(struct capi_uart_handle *handle)
{
	struct maxim_uart_priv *priv;

	if (!handle || !handle->priv)
		return -EINVAL;

	priv = handle->priv;
	/* MXC_UART_Clear*FIFO() returns int, but void on MAX32650 and MAX32665.
	 * Ignore the value so the code builds on all chips. */
	MXC_UART_ClearTXFIFO(priv->uart);

	return 0;
}

static int maxim_capi_uart_flush_rx_fifo(struct capi_uart_handle *handle)
{
	struct maxim_uart_priv *priv;

	if (!handle || !handle->priv)
		return -EINVAL;

	priv = handle->priv;
	/* MXC_UART_Clear*FIFO() returns int, but void on MAX32650 and MAX32665.
	 * Ignore the value so the code builds on all chips. */
	MXC_UART_ClearRXFIFO(priv->uart);

	return 0;
}

static int maxim_capi_uart_get_rx_fifo_count(struct capi_uart_handle *handle, uint16_t *count)
{
	struct maxim_uart_priv *priv;

	if (!handle || !handle->priv || !count)
		return -EINVAL;

	priv = handle->priv;
	*count = (uint16_t)MXC_UART_GetRXFIFOAvailable(priv->uart);

	return 0;
}

static int maxim_capi_uart_get_tx_fifo_count(struct capi_uart_handle *handle, uint16_t *count)
{
	struct maxim_uart_priv *priv;

	if (!handle || !handle->priv || !count)
		return -EINVAL;

	priv = handle->priv;
	*count = (uint16_t)MXC_UART_GetTXFIFOAvailable(priv->uart);

	return 0;
}

/**
 * @brief Send bytes and wait until the UART accepts all of them.
 * @param handle - The UART handle.
 * @param buf - The bytes to send.
 * @param len - The number of bytes.
 * @return 0 in case of success, negative errno or MSDK error otherwise.
 */
int maxim_capi_uart_transmit(struct capi_uart_handle *handle, const uint8_t *buf, uint32_t len)
{
	struct maxim_uart_priv *priv;
	uint32_t i;
	int ret;

	if (!handle || !handle->priv || !buf)
		return -EINVAL;

	priv = handle->priv;

	for (i = 0; i < len; i++) {
		ret = MXC_UART_WriteCharacter(priv->uart, buf[i]);
		if (ret != E_NO_ERROR)
			return ret;
	}

	return 0;
}

static int maxim_capi_uart_receive(struct capi_uart_handle *handle, uint8_t *buf, uint32_t len)
{
	struct maxim_uart_priv *priv;
	uint32_t i;
	int c;

	if (!handle || !handle->priv || !buf)
		return -EINVAL;

	priv = handle->priv;

	for (i = 0; i < len; i++) {
		c = MXC_UART_ReadCharacter(priv->uart);
		if (c < 0)
			return c;
		buf[i] = (uint8_t)c;
	}

	return 0;
}

static uint32_t maxim_capi_uart_read_byte(struct capi_uart_handle *handle, uint8_t *byte)
{
	struct maxim_uart_priv *priv;
	int c;

	if (!handle || !handle->priv || !byte)
		return 0;

	priv = handle->priv;
	c = MXC_UART_ReadCharacterRaw(priv->uart);
	if (c < 0)
		return 0;

	*byte = (uint8_t)c;
	return 1;
}

static uint32_t maxim_capi_uart_write_byte(struct capi_uart_handle *handle, uint8_t byte)
{
	struct maxim_uart_priv *priv;

	if (!handle || !handle->priv)
		return 0;

	priv = handle->priv;
	return MXC_UART_WriteCharacter(priv->uart, byte) == E_NO_ERROR ? 1 : 0;
}

static void maxim_capi_uart_isr(void *handle)
{
	(void)handle;
	/* No IRQ-driven transfers yet */
}

/* Unsupported ops. Each stub has the exact capi_uart_ops signature. A cast
 * function pointer is undefined behavior if the signatures differ. */
static int maxim_capi_uart_register_callback(struct capi_uart_handle *handle,
					     capi_uart_callback const callback,
					     void *const callback_arg)
{
	(void)handle; (void)callback; (void)callback_arg;
	return -ENOTSUP;
}

static int maxim_capi_uart_transmit_async(struct capi_uart_handle *handle, const uint8_t *buf,
					  uint32_t len)
{
	(void)handle; (void)buf; (void)len;
	return -ENOTSUP;
}

static int maxim_capi_uart_receive_async(struct capi_uart_handle *handle, uint8_t *buf,
					 uint32_t len)
{
	(void)handle; (void)buf; (void)len;
	return -ENOTSUP;
}

static int maxim_capi_uart_get_interrupt_reason(struct capi_uart_handle *handle,
						enum capi_uart_interrupt_reason *reason)
{
	(void)handle;
	if (reason)
		*reason = CAPI_UART_INTR_NONE;
	return -ENOTSUP;
}

static int maxim_capi_uart_get_line_status(struct capi_uart_handle *handle,
					   uint32_t *status_flags)
{
	(void)handle;
	if (status_flags)
		*status_flags = 0;
	return -ENOTSUP;
}

static int maxim_capi_uart_transmit_9bit(struct capi_uart_handle *handle, uint16_t data,
					 bool is_address)
{
	(void)handle; (void)data; (void)is_address;
	return -ENOTSUP;
}

static int maxim_capi_uart_receive_9bit(struct capi_uart_handle *handle, uint16_t *data,
					bool *is_address)
{
	(void)handle;
	if (data)
		*data = 0;
	if (is_address)
		*is_address = false;
	return -ENOTSUP;
}

static int maxim_capi_uart_set_flow_control_state(struct capi_uart_handle *handle,
						  bool rts_state, bool cts_state)
{
	(void)handle; (void)rts_state; (void)cts_state;
	return -ENOTSUP;
}

static int maxim_capi_uart_get_flow_control_state(struct capi_uart_handle *handle,
						  bool *rts_state, bool *cts_state)
{
	(void)handle;
	if (rts_state)
		*rts_state = false;
	if (cts_state)
		*cts_state = false;
	return -ENOTSUP;
}

static int maxim_capi_uart_set_irq_tx(struct capi_uart_handle *handle, bool enable)
{
	(void)handle; (void)enable;
	return -ENOTSUP;
}

static int maxim_capi_uart_irq_tx_ready(struct capi_uart_handle *handle, bool *ready)
{
	(void)handle;
	if (ready)
		*ready = false;
	return -ENOTSUP;
}

static int maxim_capi_uart_irq_tx_complete(struct capi_uart_handle *handle, bool *complete)
{
	(void)handle;
	if (complete)
		*complete = false;
	return -ENOTSUP;
}

static int maxim_capi_uart_set_irq_rx(struct capi_uart_handle *handle, bool enable)
{
	(void)handle; (void)enable;
	return -ENOTSUP;
}

static int maxim_capi_uart_irq_rx_ready(struct capi_uart_handle *handle, bool *ready)
{
	(void)handle;
	if (ready)
		*ready = false;
	return -ENOTSUP;
}

static int maxim_capi_uart_set_irq_err(struct capi_uart_handle *handle, bool enable)
{
	(void)handle; (void)enable;
	return -ENOTSUP;
}

static int maxim_capi_uart_is_irq_pending(struct capi_uart_handle *handle, bool *pending)
{
	(void)handle;
	if (pending)
		*pending = false;
	return -ENOTSUP;
}

const struct capi_uart_ops maxim_capi_uart_ops = {
	.init = maxim_capi_uart_init,
	.deinit = maxim_capi_uart_deinit,
	.get_line_config = maxim_capi_uart_get_line_config,
	.set_line_config = maxim_capi_uart_set_line_config,
	.enable_fifo = maxim_capi_uart_enable_fifo,
	.flush_tx_fifo = maxim_capi_uart_flush_tx_fifo,
	.flush_rx_fifo = maxim_capi_uart_flush_rx_fifo,
	.get_rx_fifo_count = maxim_capi_uart_get_rx_fifo_count,
	.get_tx_fifo_count = maxim_capi_uart_get_tx_fifo_count,
	.transmit = maxim_capi_uart_transmit,
	.receive = maxim_capi_uart_receive,
	.register_callback = maxim_capi_uart_register_callback,
	.transmit_async = maxim_capi_uart_transmit_async,
	.receive_async = maxim_capi_uart_receive_async,
	.get_interrupt_reason = maxim_capi_uart_get_interrupt_reason,
	.get_line_status = maxim_capi_uart_get_line_status,
	.transmit_9bit = maxim_capi_uart_transmit_9bit,
	.receive_9bit = maxim_capi_uart_receive_9bit,
	.set_flow_control_state = maxim_capi_uart_set_flow_control_state,
	.get_flow_control_state = maxim_capi_uart_get_flow_control_state,
	.isr = maxim_capi_uart_isr,
	.read_byte = maxim_capi_uart_read_byte,
	.write_byte = maxim_capi_uart_write_byte,
	.set_irq_tx = maxim_capi_uart_set_irq_tx,
	.irq_tx_ready = maxim_capi_uart_irq_tx_ready,
	.irq_tx_complete = maxim_capi_uart_irq_tx_complete,
	.set_irq_rx = maxim_capi_uart_set_irq_rx,
	.irq_rx_ready = maxim_capi_uart_irq_rx_ready,
	.set_irq_err = maxim_capi_uart_set_irq_err,
	.is_irq_pending = maxim_capi_uart_is_irq_pending,
};

/* stdio: capi_stdio_init() calls maxim_uart_stdio_enable(), which selects the
 * UART for the newlib _write() syscall. capi-stm32 uses the same method. */

#include <stdio.h>

/**
 * @brief Select the UART for stdout and stderr.
 * @param handle - The UART handle.
 * @return 0 in case of success, -EINVAL if handle is NULL.
 */
int maxim_uart_stdio_enable(struct capi_uart_handle *handle)
{
	if (!handle)
		return -EINVAL;

	uart_stdio_handle = handle;
	setvbuf(stdout, NULL, _IONBF, 0);

	return 0;
}

#define STDOUT_FILENO 1
#define STDERR_FILENO 2

/**
 * @brief Newlib write syscall. Sends stdout and stderr to the stdio UART.
 * @param fd - The file descriptor.
 * @param ptr - The data.
 * @param len - The number of bytes.
 * @return The number of bytes written, or -1 and errno on error.
 */
int _write(int fd, char *ptr, int len)
{
	int ret;

	if (fd == STDOUT_FILENO || fd == STDERR_FILENO) {
		ret = maxim_capi_uart_transmit(uart_stdio_handle, (uint8_t *)ptr, len);
		if (ret < 0) {
			errno = -ret;
			return -1;
		}

		return len;
	}

	errno = EBADF;
	return -1;
}
