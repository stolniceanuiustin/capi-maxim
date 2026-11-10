/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_capi_irq.c
 *   @brief  NVIC interrupt control for CAPI. Works on every supported chip.
*******************************************************************************/

#include <string.h>
#include <errno.h>
#include "mxc_device.h"
#include "capi_irq.h"

/* Every supported chip has one IRQn per peripheral source. This includes one
 * IRQn per GPIO port. No pin-to-IRQn map is needed, unlike the STM32 EXTI. */
#define MAXIM_CAPI_IRQ_MAX_IRQS MXC_IRQ_EXT_COUNT

struct maxim_capi_irq_entry {
	capi_isr_callback_t callback;
	void *arg;
	bool enabled;
};

static struct maxim_capi_irq_entry irq_table[MAXIM_CAPI_IRQ_MAX_IRQS];
static bool irq_initialized;

static inline bool is_valid_irq(uint32_t irq)
{
	return irq < MAXIM_CAPI_IRQ_MAX_IRQS;
}

/**
 * @brief Clear the callback table once.
 * @param config - Not used.
 * @return 0 in case of success.
 */
int capi_irq_init(struct capi_irq_config *config)
{
	(void)config;

	if (irq_initialized)
		return 0;

	memset(irq_table, 0, sizeof(irq_table));
	irq_initialized = true;

	return 0;
}

/**
 * @brief Disable all enabled IRQs and clear the callback table.
 * @return 0 in case of success.
 */
int capi_irq_deinit(void)
{
	uint32_t i;

	if (!irq_initialized)
		return 0;

	for (i = 0; i < MAXIM_CAPI_IRQ_MAX_IRQS; i++) {
		if (irq_table[i].enabled) {
			NVIC_DisableIRQ((IRQn_Type)i);
			irq_table[i].enabled = false;
		}
		irq_table[i].callback = NULL;
		irq_table[i].arg = NULL;
	}

	irq_initialized = false;

	return 0;
}

int capi_irq_global_enable(void)
{
	__enable_irq();
	return 0;
}

int capi_irq_global_disable(void)
{
	__disable_irq();
	return 0;
}

int capi_irq_enable(uint32_t irq)
{
	if (!irq_initialized)
		return -ENODEV;
	if (!is_valid_irq(irq))
		return -EINVAL;

	NVIC_EnableIRQ((IRQn_Type)irq);
	irq_table[irq].enabled = true;

	return 0;
}

int capi_irq_disable(uint32_t irq)
{
	if (!irq_initialized)
		return -ENODEV;
	if (!is_valid_irq(irq))
		return -EINVAL;

	NVIC_DisableIRQ((IRQn_Type)irq);
	irq_table[irq].enabled = false;

	return 0;
}

/**
 * @brief Record the callback for an IRQ.
 * @param irq - The IRQn.
 * @param isr - The callback.
 * @param arg - Argument for the callback.
 * @return 0 in case of success, negative errno otherwise.
 *
 * Nothing calls the callback yet. No peripheral ISR in this package calls
 * maxim_irq_dispatch(). A future IRQ-driven driver must wire a vector to it.
 */
int capi_irq_connect(uint32_t irq, capi_isr_callback_t isr, void *arg)
{
	if (!irq_initialized)
		return -ENODEV;
	if (!is_valid_irq(irq) || !isr)
		return -EINVAL;

	irq_table[irq].callback = isr;
	irq_table[irq].arg = arg;

	return 0;
}

int capi_irq_clear_pending(uint32_t irq)
{
	if (!irq_initialized)
		return -ENODEV;
	if (!is_valid_irq(irq))
		return -EINVAL;

	NVIC_ClearPendingIRQ((IRQn_Type)irq);

	return 0;
}

int capi_irq_get_status(uint32_t irq, uint32_t *pactive)
{
	if (!irq_initialized)
		return -ENODEV;
	if (!is_valid_irq(irq) || !pactive)
		return -EINVAL;

	*pactive = NVIC_GetPendingIRQ((IRQn_Type)irq) || NVIC_GetActive((IRQn_Type)irq);

	return 0;
}

int capi_irq_set_priority(uint32_t irq, uint32_t priority)
{
	if (!irq_initialized)
		return -ENODEV;
	if (!is_valid_irq(irq))
		return -EINVAL;

	NVIC_SetPriority((IRQn_Type)irq, priority);

	return 0;
}

int capi_irq_get_priority(uint32_t irq, uint32_t *priority)
{
	if (!irq_initialized)
		return -ENODEV;
	if (!is_valid_irq(irq) || !priority)
		return -EINVAL;

	*priority = NVIC_GetPriority((IRQn_Type)irq);

	return 0;
}

/**
 * @brief Not supported. MXC_GPIO_IntConfig() sets the GPIO trigger per pin.
 * @return -ENOTSUP always. The future gpio_irq driver must do this.
 */
int capi_irq_set_level_edge_trigger(uint32_t irq, enum capi_irq_trig_level trigger)
{
	(void)irq;
	(void)trigger;

	return -ENOTSUP;
}

/**
 * @brief Call the callback of an IRQ.
 * @param irq - The IRQn.
 *
 * A vector ISR must call this function. No ISR in this package does yet.
 */
void maxim_irq_dispatch(uint32_t irq)
{
	const struct maxim_capi_irq_entry *entry;

	if (!is_valid_irq(irq))
		return;

	entry = &irq_table[irq];
	if (entry->callback)
		entry->callback(entry->arg);
}
