/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_i2c_transaction.h
 *   @brief  Bounded I2C controller transaction.
*******************************************************************************/
#ifndef MAXIM_I2C_TRANSACTION_H
#define MAXIM_I2C_TRANSACTION_H
#include "i2c.h"
/**
 * @brief Run a synchronous I2C controller transaction.
 * @param req - The MSDK request.
 * @return 0 in case of success, negative errno otherwise.
 */
int maxim_i2c_master_transaction(mxc_i2c_req_t *req);
#endif
