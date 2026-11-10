/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_capi_uart.h
 *   @brief  UART ops for CAPI on Maxim MCUs.
*******************************************************************************/
#ifndef MAXIM_CAPI_UART_H
#define MAXIM_CAPI_UART_H

#include "capi_uart.h"
#include "uart.h"

/** CAPI UART ops for Maxim MCUs. */
extern const struct capi_uart_ops maxim_capi_uart_ops;

/** Send bytes in blocking mode. The stdio code uses it. */
int maxim_capi_uart_transmit(struct capi_uart_handle *handle, const uint8_t *buf, uint32_t len);

/** Select the UART for stdout and stderr. */
int maxim_uart_stdio_enable(struct capi_uart_handle *handle);

#endif /* MAXIM_CAPI_UART_H */
