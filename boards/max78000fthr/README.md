# max78000fthr

The MAX78000FTHR: a Feather board with the MAX78000 microcontroller and an on-board DAPLink debug
probe, flashed and used over one USB cable.

## Identify the board

The name is printed on the board. The MAX78000FTHR is the one with a camera. Over USB it shows the
same DAPLink as the MAX32655FTHR, so a host cannot tell the two apart.

## Build and flash

| Setting | Value |
|---|---|
| CMake | `-DPLATFORM=maxim -DBOARD=max78000fthr -DTARGET=max78000` |
| Configure prints | `Detected Maxim MCU: max78000` |
| Flasher | ADI's OpenOCD fork (`/usr/local/bin/openocd` when installed there). Debian's `/usr/bin/openocd` cannot flash this chip |
| IIO | the CAPI IIO example has no preset for this board; an app can serve the ADXL355 Pmod itself (no-OS-click `drivers/accel/adxl355/README.md`, "IIO device"; not run yet) |

- An image built for the MAX32655FTHR fails to flash here, or leaves a silent board.
- **MSDK v2024_10 does not declare `MXC_SPI_HWSSControl()` for the MAX78000**, and capi-maxim
  calls it. GCC 14 makes that an error (`implicit declaration of function 'MXC_SPI_HWSSControl'`).
  An app adds this line to its `CMakeLists.txt`, before `capi_create_application()`:

  ```cmake
  add_compile_options(-Wno-error=implicit-function-declaration)
  ```

- **Two boards on one host.** The build's `flash` and `reset` targets run OpenOCD without a probe
  serial, so with two CMSIS-DAP probes (two DAPLinks, or a DAPLink and an ST-LINK) plugged in,
  OpenOCD picks one itself and may flash the other board. Name the probe instead. Its serial is
  the long hex in the board's `/dev/serial/by-id/usb-ARM_DAPLink_CMSIS-DAP_<serial>-if01` entry:

  ```bash
  openocd -f <build dir>/openocd.cfg -c "adapter serial <serial>" -c "program <build dir>/<app>.elf verify reset exit"
  openocd -f <build dir>/openocd.cfg -c "adapter serial <serial>" -c "init; reset run; shutdown"
  ```

  OpenOCD prints `CMSIS-DAP: Serial# = <serial>`: check it is this board's.

## USB and console

- The DAPLink shows up as `/dev/serial/by-id/usb-ARM_DAPLink_CMSIS-DAP_*-if01` (grep pattern
  `DAPLink.*-if01`). That entry is the console; resolve it with `readlink -f`.
- Console: UART0, 115200 8N1, through the DAPLink (`bsp_uart_cfg` in `bsp/parameters.h`).
- The console is a separate USB function from the flasher, so a serial viewer can stay open while
  the board is flashed.
- OpenOCD `Error: unable to find a matching CMSIS-DAP device` means the board is not on USB.

## LEDs and buttons

From the BSP (`bsp/parameters.h`): `bsp_led_red/green/blue`, `bsp_button1/2`. Their
`port_handle` is NULL until you init the port and set it.

| Item | Pin | BSP config |
|---|---|---|
| LEDs red, green, blue | GPIO2 pins 0..2 | `bsp_gpio0_cfg` (it is physical GPIO2) |
| SW1 | P0_2 | `bsp_button1_gpio_cfg` |
| SW2 | P1_7 | `bsp_button2_gpio_cfg` |

If "on" turns an LED off, invert the polarity. Init each physical GPIO port once and share its handle.

## Pmods through the FTHR-PMD-INTZ hat

Setup, as one list for the person at the board:

1. The **FTHR-PMD-INTZ** hat plugged onto the Feather board, all header pins in their holes.
2. The Pmod in the hat's **P6** socket: the SPI Pmod socket, on the **left**. P7, on the right, is
   the I2C socket and does not work for SPI Pmods. The Pmod's pin 1 (square pad, marked CS) goes
   to pin 1 of P6.
3. The hat's jumpers **P5** and **P2** both on **3V3** (that is how the hat ships).
4. The **microSD slot empty**. The card shares the Pmod's SPI bus.
5. The board's USB cable into the computer.

The hat routes the Feather pins to P6 through an ADG3308 level translator. The pin behind each
signal comes from the MAX78000FTHR datasheet, Table 2 "J4".

| Pmod pin (P6) | Feather | MAX78000FTHR |
|---|---|---|
| 1 CS | D9 | P0_11 |
| 2 MOSI, 3 MISO, 4 SCLK | MO, MI, SCK | SPI0: P0_5, P0_6, P0_7, CAPI SPI identifier **1** |
| 7 | D13 | P1_6 |
| 8 | D12 | **MAX20303 PMIC MPC3**, not an MCU pin |
| 9 | D11 | P0_9 (shared with the microSD and the QSPI SRAM) |
| 10 | D10 | P0_8 (shared with the microSD and the QSPI SRAM) |

- The CAPI SPI identifier is swapped against the MSDK name (`MXC_SPI_GET_SPI()`): identifier 1 is
  SPI0.
- Drive CS as a **GPIO** chip select (`cs_gpio`). capi-maxim lowers and raises it around each
  transfer and switches the hardware SS off.
- **microSD:** the slot shares SPI0 with the Pmod; keep it empty. D10 and D11 (P0_8, P0_9)
  are also wired to the microSD and the QSPI SRAM: use them as inputs only.
- Pmod pin 8 is an output of the MAX20303 PMIC (on I2C1, P0_16/P0_17), driven with MSDK's
  `max20303` driver. An app that uses it adds the driver to its build:

  ```cmake
  if(BOARD STREQUAL "max78000fthr")
      # Pmod pin 8 (RESET) is an output of the MAX20303 PMIC on this board.
      set(PMIC_DIR "$ENV{MAXIM_SDK_PATH}/Libraries/MiscDrivers/PMIC")
      list(APPEND BOARD_EXTRA_SRCS "${PMIC_DIR}/max20303.c")
      list(APPEND BOARD_EXTRA_INCS "${PMIC_DIR}")
  endif()
  ```

### Pmod pin file for a CAPI app

`src/board_pmod_max78000fthr.c`, behind a `board_pmod.h` that declares
`board_pmod_spi_cfg` (the controller on Pmod pins 2-4), `board_pmod_cs_get()` (Pmod pin 1 as a
GPIO output, high) and `board_pmod_reset_pulse()` (Pmod pin 8: low, 1 ms, high, 10 ms):

```c
#include "board_pmod.h"
#include "capi_time.h"
#include "maxim_capi_spi.h"
#include "maxim_capi_gpio.h"
#include "mxc_device.h"
#include "max20303.h"

#define PMOD_CS_PIN     11 /* P0_11 */
#define PMOD_RESET_MPC  3  /* MPCn is "GPIO n" in MSDK's max20303 driver */

struct capi_spi_config board_pmod_spi_cfg = {
	.ops = &maxim_capi_spi_ops,
	.identifier = 1,                /* SPI0 */
};

static struct maxim_gpio_extra_config port0_extra = { .port = MXC_GPIO0 };
static struct capi_gpio_port_config port0_cfg = {
	.ops = &maxim_capi_gpio_ops, .num_pins = 32, .extra = &port0_extra,
};
static struct capi_gpio_port_handle *port0;

int board_pmod_cs_get(struct capi_gpio_pin *cs)
{
	int ret = 0;

	if (!port0)
		ret = capi_gpio_port_init(&port0, &port0_cfg);
	if (ret)
		return ret;
	cs->port_handle = port0;
	cs->number = PMOD_CS_PIN;
	ret = capi_gpio_pin_set_direction(cs, CAPI_GPIO_OUTPUT);
	if (!ret)
		ret = capi_gpio_pin_set_raw_value(cs, CAPI_GPIO_HIGH);
	return ret;
}

int board_pmod_reset_pulse(void)
{
	int ret = max20303_init(MXC_I2C1);   /* the PMIC is on I2C1, P0_16/P0_17 */

	if (!ret)
		ret = max20303_gpio(PMOD_RESET_MPC, 0);
	if (ret)
		return ret;
	capi_wait_ms(1);
	ret = max20303_gpio(PMOD_RESET_MPC, 1);
	capi_wait_ms(10);
	return ret;
}
```

## SPI with capi-maxim

- **SPI modes 2 and 3 do not work with a GPIO chip select.** MSDK v2024_10 switches the SPI block
  off and on at the start of each transfer, and SCLK drops low when it comes back on. With CPOL=1
  and CS already low, the device sees an extra clock edge and every frame shifts by one bit. Use
  mode 0 or 1. (A capi-maxim fix, `req.ssDeassert = device->cs_gpio ? 0 : 1`, is proposed and not
  applied.)
- **`capi_spi_read_command()` hangs.** Use `capi_spi_transceive()` with equal `tx_size` and
  `rx_size`, and drop the reply bytes that came in while the command went out.

## GPIO

**Never drive many GPIO pins at once:** a test that drove every free pin high put this
board in a reset loop. Drive only the pins in the table above.

## Pmod drivers

Details, code and expected readings are in the drivers' READMEs in no-OS-click
(`drivers/accel/adxl355`, `drivers/adc-dac/ad5592r`).

## Troubleshooting

| Symptom | Cause and fix |
|---|---|
| Console shows only `*` characters, or nothing after a replug | A known MAX78000FTHR DAPLink bug. Unplug the board's USB cable, wait 5 s, plug it back in. Do not change the baud rate or the code. It can follow a second flash and an OpenOCD `reset run` with the console open; reopening the port does not clear it, only the replug does |
| ADXL355 IDs read `0x00`/`0xFF` | Pmod not in P6, or not seated; P5 not on 3V3; a microSD card in the slot |
| Build: `implicit declaration of function 'MXC_SPI_HWSSControl'` as an error | The `add_compile_options` line above is missing |
| Board reset-loops after a GPIO change | Too many pins driven at once; drive only the Pmod pins above |
| Flash fails or the board stays silent after a flash | The image was built for the other board: check the name printed on the board |
