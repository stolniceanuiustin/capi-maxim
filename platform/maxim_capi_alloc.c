/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_capi_alloc.c
 *   @brief  Memory allocation for CAPI. Calls the C library heap.
*******************************************************************************/

#include "capi_alloc.h"
#include <stdlib.h>

/** @brief Allocate memory from the C library heap. */
void *capi_malloc_impl(size_t size)
{
	return malloc(size);
}

/** @brief Free memory from the C library heap. */
void capi_free_impl(void *ptr)
{
	free(ptr);
}

/** @brief Allocate zeroed memory from the C library heap. */
void *capi_calloc_impl(size_t num, size_t size)
{
	return calloc(num, size);
}

/** @brief Resize memory in the C library heap. */
void *capi_realloc_impl(void *ptr, size_t size)
{
	return realloc(ptr, size);
}
