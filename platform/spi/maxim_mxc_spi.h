/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/***************************************************************************//**
 *   @file   maxim_mxc_spi.h
 *   @brief  The MSDK SPI controller init call that differs between chips.
*******************************************************************************/
#ifndef MAXIM_MXC_SPI_H
#define MAXIM_MXC_SPI_H

#include "mxc_device.h"
#include "spi.h"

/*
 * MSDK has one spi_<die>.c per die. Each one has its own MXC_SPI_Init()
 * argument on top of the shared spi_reva<n>.c. The layout is the same as
 * in platform/uart. The file maxim_capi_spi.c does not depend on the chip.
 * Exactly one maxim_mxc_spi_<die>.c is built. Its name is the MSDK die.
 *
 * Unlike UART, the die is always MAXIM_CHIP_ME_SUFFIX. MSDK has no
 * spi_ai85.c, so MAX78000 uses spi_me17.c, like MAX32655. MSDK also has
 * spi_<die>_v2.c for the v2 SPI API (selected with MXC_SPI_VERSION). All
 * supported chips use v1. A v2 chip needs its own maxim_mxc_spi_<die>_v2.c.
 *
 * Last argument of MXC_SPI_Init(), checked by compiling against each chip
 * spi.h:
 *
 *   die    chip       last argument
 *   me10   MAX32650   (none)
 *   me11   MAX32660   (none)
 *   me12   MAX32662   mxc_spi_pins_t (a different struct, see below)
 *   me14   MAX32665   sys_map_t
 *   me15   MAX32670   (none)
 *   me17   MAX32655   mxc_spi_pins_t
 *   me18   MAX32690   mxc_spi_pins_t
 *   me21   MAX32672   (none)
 *   me17   MAX78000   mxc_spi_pins_t (no spi_ai85.c exists)
 *
 * The mxc_spi_pins_t name is the same on three dies, but the struct is not:
 * - me17: clock, ss0, ss1, ss2, miso, mosi, sdio2, sdio3, vddioh.
 * - me18: as me17, plus drvstr.
 * - me12: clock, ss0, rsv0, rsv1, miso, mosi, rsv2, rsv3, vssel, map_a.
 *   It has no ss1 or ss2, and vssel replaces vddioh.
 * The die-based wrappers hide these differences.
 */

/**
 * @brief Call MXC_SPI_Init() for the active die.
 * @param spi - The controller registers.
 * @param num_native_cs - Native SS lines (SS0..) to mux to the SPI
 *                        function, 0-3. A die with fewer lines rejects
 *                        the request.
 * @param hz - The bus clock in Hz.
 * @return The MSDK E_* code from MXC_SPI_Init().
 *
 * The call sets controller mode. It muxes the clock, MISO and MOSI pins
 * and the requested SS pins.
 */
int maxim_mxc_spi_init(mxc_spi_regs_t *spi, uint32_t num_native_cs, uint32_t hz);

#endif /* MAXIM_MXC_SPI_H */
