# CAPI Pmod apps on the Maxim FTHR boards: how to generate them

These apps are not shipped as code. Generate the files for the user's goal from this page (the
folder, the build files, the start and end of `main.c`, the pitfalls), the board READMEs (the Pmod
pin files and any board lines for `CMakeLists.txt`) and the Pmod's README (the driver lines, the
required setup and the critical code). The README paths are in `SKILL.md`.

## Folder

`$CAPI_WORKSPACE/<app>/` (next to `capi`, `capi-maxim` and `no-OS-click`, not inside a repo):

```
CMakeLists.txt  module.yml  project.conf  .gitignore
src/main.c  src/board_pmod.h  src/board_pmod_max78000fthr.c  src/board_pmod_max32655fthr.c
```

Start `main.c`, the board `.c` and `.h` files, `CMakeLists.txt`, `module.yml` and `project.conf`
with `Copyright (c) 2026 Analog Devices, Inc.` and `SPDX-License-Identifier: BSD-3-Clause` (`/* */`
in C, `#` in the others). `.gitignore` gets no header.

## CMakeLists.txt

The order matters. `<app>` is the project and target name, the same as the folder (`capi-adxl355-demo`; hyphens or
underscores both build).

```cmake
cmake_minimum_required(VERSION 3.27)

if(NOT DEFINED CAPI_DIR)
    if(NOT DEFINED ENV{CAPI_DIR})
        message(FATAL_ERROR "CAPI_DIR not set. Export CAPI_DIR=/path/to/capi or pass -DCAPI_DIR=...")
    endif()
    set(CAPI_DIR "$ENV{CAPI_DIR}")
endif()
include("${CAPI_DIR}/sdk/cmake/capi_create_application.cmake")

capi_resolve_platform()            # before project(): CMake reads the toolchain file there
project(<app> LANGUAGES C ASM)     # a literal call, not inside a macro

# Needed by the MSDK on some boards (see the board READMEs, "Build and flash").
# Must come before capi_create_application.
add_compile_options(-Wno-error=implicit-function-declaration)

get_filename_component(NO_OS_CLICK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../no-OS-click" ABSOLUTE)
file(GLOB UTIL_SRCS CONFIGURE_DEPENDS "${NO_OS_CLICK_DIR}/util/src/*.c")

# The Pmod pins differ per board: src/board_pmod_<BOARD>.c.
set(BOARD_PMOD_SRC "${CMAKE_CURRENT_SOURCE_DIR}/src/board_pmod_${BOARD}.c")
if(NOT EXISTS "${BOARD_PMOD_SRC}")
    message(FATAL_ERROR "No Pmod pin file for BOARD=${BOARD}: ${BOARD_PMOD_SRC}")
endif()
set(BOARD_EXTRA_SRCS "")
set(BOARD_EXTRA_INCS "")
# <board blocks>: the if(BOARD STREQUAL ...) block each board README gives, if any

capi_create_application(<app>
    SOURCES src/main.c "${BOARD_PMOD_SRC}" ${BOARD_EXTRA_SRCS} <driver sources> ${UTIL_SRCS})
target_include_directories(<app> PRIVATE
    <driver dir> "${NO_OS_CLICK_DIR}/util/include" ${BOARD_EXTRA_INCS})
```

`<driver sources>` and `<driver dir>` are on the Pmod's README. For an app with no driver (code
that talks to the chip's registers itself) the last two calls are:

```cmake
capi_create_application(<app>
    SOURCES src/main.c "${BOARD_PMOD_SRC}" ${BOARD_EXTRA_SRCS} ${UTIL_SRCS})
target_include_directories(<app> PRIVATE "${NO_OS_CLICK_DIR}/util/include" ${BOARD_EXTRA_INCS})
```

## module.yml, project.conf, .gitignore

```yaml
name: <app>
type: application
version: "0.1.0"
description: "<one line: what it does, which Pmod>"
capi_version_requirement: ">=0.9.0"
depends:
  platform:
    maxim: {git: "https://github.com/analogdevicesinc/capi-maxim.git", checkout: main}
```

`project.conf`, one per line: `CONFIG_UART=y`, `CONFIG_SPI=y`, `CONFIG_GPIO=y`,
`CONFIG_SPI_MAXIM=y`. `.gitignore`: `build/`, `build-*/`, `capi.lock.yml`.

## Board pin files

`src/board_pmod_<board>.c` hold everything that differs per board; copy them from the board
READMEs ("Pmod pin file for a CAPI app"). Both implement this header:

### src/board_pmod.h

```c
#include "capi_spi.h"
#include "capi_gpio.h"

extern struct capi_spi_config board_pmod_spi_cfg;   /* the controller on Pmod pins 2-4 */
int board_pmod_cs_get(struct capi_gpio_pin *cs);    /* Pmod pin 1 as GPIO, output, high */
int board_pmod_reset_pulse(void);                   /* Pmod pin 8: low, 1 ms, high, 10 ms */
```

Add functions for pins 7, 9 or 10 (as inputs) only when the app uses them, with the pins from the
board READMEs. Keep `board_pmod_reset_pulse()` even when the Pmod does not need it, so every Pmod
shares the board files.

## src/main.c: start and end

```c
#include "capi_platform.h"
#include "capi_time.h"
#include "capi_uart.h"
#include "capi_spi.h"
#include "capi_gpio.h"
#include "parameters.h"    /* bsp_uart_cfg, LEDs, buttons */
#include "board_pmod.h"
#include <stdio.h>
#include <stdint.h>

int main(void)
{
	struct capi_uart_handle *uart = NULL;
	struct capi_spi_controller_handle *spi = NULL;
	struct capi_gpio_pin cs;
	int ret;

	capi_platform_init();
	capi_uart_init(&uart, &bsp_uart_cfg);
	capi_stdio_init(uart);              /* printf reaches the console only after this */
	capi_wait_ms(200);
	printf("\r\n*** <app>: <Pmod> ***\r\n\r\n");

	/* If the Pmod's README asks for it, call board_pmod_reset_pulse() here,
	 * before anything on the SPI bus. */
	ret = board_pmod_cs_get(&cs);
	if (!ret)
		ret = capi_spi_init(&spi, &board_pmod_spi_cfg);
	if (ret)
		goto halt;

	struct capi_spi_device spi_dev = {
		.controller = spi,
		.max_speed_hz = <from the Pmod README>,
		.mode = <from the Pmod README>,
		.cs_gpio = &cs,
		.cs_gpio_num = 1,
	};
	/* ... Pmod setup, then the ID or read-back check, printed next to the expected value ... */

	while (1) {
		/* ... read, print one line ... */
		capi_wait_ms(1000);
	}

halt:
	while (1) {                           /* keep printing: the console may be opened late */
		printf("Stopped: error %d\r\n", ret);
		capi_wait_ms(1000);
	}
}
```

Use `\r\n` in every `printf` (the console is a raw UART).

## IIO app

An IIO app (only for a Pmod whose README has an "IIO device" section) is the console app with
these changes. Everything else (folder, pin files, board blocks, `project.conf`) stays the same.

`CMakeLists.txt`: the driver and its IIO support as sources, then libiio's CAPI port:

```cmake
set(PART_DIR "${NO_OS_CLICK_DIR}/drivers/<class>/<part>")     # from the Pmod README
file(GLOB PART_SRCS CONFIGURE_DEPENDS "${PART_DIR}/*.c" "${PART_DIR}/iio/*.c")

capi_create_application(<app>
    SOURCES src/main.c "${BOARD_PMOD_SRC}" ${BOARD_EXTRA_SRCS} ${PART_SRCS} ${UTIL_SRCS})
target_include_directories(<app> PRIVATE
    "${PART_DIR}" "${PART_DIR}/iio" "${NO_OS_CLICK_DIR}/util/include" ${BOARD_EXTRA_INCS})

# libiio's CAPI port, the package libiio in module.yml (LIBIIO_DIR).
add_subdirectory("${LIBIIO_DIR}" "${CMAKE_BINARY_DIR}/libiio")
target_link_libraries(<app> PRIVATE libiio::capi)
```

`module.yml`: add the package under `depends`:

```yaml
  packages:
    - libiio: {version: ">=1.0.0", git: "https://github.com/CioRadu1/libiio.git", checkout: capi-port-without-capi-value, subdir: capi}
```

`src/main.c`: the same start (platform, UART, SPI controller, `spi_dev`) **without**
`capi_stdio_init()`, the banner or any `printf`: the console UART carries the IIO protocol. Then
the part's setup and registration from the Pmod README, and as the last line
`return iiod_uart_run(uart, NULL);`. On an error, still serve the context (it then has 0 devices)
instead of a printing loop.

Build with the Arm GNU toolchain release first on `PATH` and `LIBIIO_DIR` set (the skill's
step 2); the system compiler stops on `PRIu64` in libiio.

## Pitfalls (each one was hit)

The board and Pmod READMEs list the pitfalls tied to a chip or a board (SPI modes, the SPI read
call that hangs, pins that must not be driven, build errors). These apply to every app:

- **No 64-bit `PRI*` macros:** Debian's arm-none-eabi newlib lacks `PRId64` and friends, and the
  build fails (`expected ')' before 'PRId64'`). Print with `%ld` and a `(long)` cast; do the maths
  in `int64_t` if it can overflow 32 bits, then cast. Floating-point `printf` is not proven with
  this toolchain: print fixed-point values with integers (`mg`, `mV`, tenths of a degree). Mind
  the sign: build the text from the absolute value and print the `-` yourself, or -0.5 shows as
  `0.5`.
- **`cmake --fresh` every time:** an old build folder keeps its old compiler and OpenOCD.
- **Do not edit the repos.** If a fix in capi-maxim or no-OS-click looks needed, work around it
  in the app and report it.
