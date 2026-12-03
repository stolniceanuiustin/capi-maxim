# max32655fthr

The MAX32655FTHR: a Feather board with the MAX32655 microcontroller and an on-board DAPLink debug
probe, flashed and used over one USB cable.

## Identify the board

The name is printed on the board. Over USB it shows the same DAPLink as the MAX78000FTHR, so a
host cannot tell the two apart. (The MAX78000FTHR is the one with a camera.)

## Build and flash

| Setting | Value |
|---|---|
| CMake | `-DPLATFORM=maxim -DBOARD=max32655fthr -DTARGET=max32655` |
| Configure prints | `Detected Maxim MCU: max32655` |
| Flasher | ADI's OpenOCD fork (`/usr/local/bin/openocd` when installed there). Debian's `/usr/bin/openocd` cannot flash this chip |
| IIO | the CAPI IIO example has no preset for this board; an app can serve the ADXL355 Pmod itself (no-OS-click `drivers/accel/adxl355/README.md`, "IIO device"; not run yet) |

An image built for the MAX78000FTHR fails to flash here, or leaves a silent board.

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
| LEDs | P0_18, P0_19, P0_26 | `bsp_gpio0_cfg` (GPIO0) |
| Buttons | P0_2, P0_3 | `bsp_gpio0_cfg` (GPIO0) |

If "on" turns an LED off, invert the polarity. Init each physical GPIO port once and share its handle: the Pmod CS, the LEDs
and the buttons are all on GPIO0.

## Pmods through the FTHR-PMD-INTZ hat

Setup, as one list for the person at the board:

1. The **FTHR-PMD-INTZ** hat plugged onto the Feather board, all header pins in their holes.
2. The Pmod in the hat's **P6** socket: the SPI Pmod socket, on the **left**. P7, on the right, is
   the I2C socket and does not work for SPI Pmods. The Pmod's pin 1 (square pad, marked CS) goes
   to pin 1 of P6.
3. The hat's jumpers **P5** and **P2** both on **3V3** (that is how the hat ships).
4. The board's USB cable into the computer.

The hat routes the Feather pins to P6 through an ADG3308 level translator. The pin behind each
signal comes from the MAX32655FTHR datasheet, Tables 1 and 2 "J9"/"J7".

| Pmod pin (P6) | Feather | MAX32655FTHR |
|---|---|---|
| 1 CS | D9 | P0_20 |
| 2 MOSI, 3 MISO, 4 SCLK | MO, MI, SCK | SPI1: P0_21, P0_22, P0_23, CAPI SPI identifier **0** |
| 7 | D13 | P1_6 |
| 8 | D12 | P1_7 |
| 9 | D11 | P0_25 |
| 10 | D10 | P0_24 |

- The CAPI SPI identifier is swapped against the MSDK name (`MXC_SPI_GET_SPI()`): identifier 0 is
  SPI1.
- Drive CS as a **GPIO** chip select (`cs_gpio`). capi-maxim lowers and raises it around each
  transfer and switches the hardware SS off.
- The app template has extra build sources only for the MAX78000FTHR; none are needed for this board.

### Pmod pin file for a CAPI app

`src/board_pmod_max32655fthr.c`, behind a `board_pmod.h` that declares
`board_pmod_spi_cfg` (the controller on Pmod pins 2-4), `board_pmod_cs_get()` (Pmod pin 1 as a
GPIO output, high) and `board_pmod_reset_pulse()` (Pmod pin 8: low, 1 ms, high, 10 ms):

```c
#include "board_pmod.h"
#include "capi_time.h"
#include "maxim_capi_spi.h"
#include "maxim_capi_gpio.h"
#include "mxc_device.h"

#define PMOD_CS_PIN     20 /* P0_20 */
#define PMOD_RESET_PIN  7  /* P1_7 */

struct capi_spi_config board_pmod_spi_cfg = {
	.ops = &maxim_capi_spi_ops,
	.identifier = 0,                /* SPI1 */
};

static struct maxim_gpio_extra_config port0_extra = { .port = MXC_GPIO0 };
static struct capi_gpio_port_config port0_cfg = {
	.ops = &maxim_capi_gpio_ops, .num_pins = 32, .extra = &port0_extra,
};
static struct capi_gpio_port_handle *port0;
static struct maxim_gpio_extra_config port1_extra = { .port = MXC_GPIO1 };
static struct capi_gpio_port_config port1_cfg = {
	.ops = &maxim_capi_gpio_ops, .num_pins = 10, .extra = &port1_extra,
};
static struct capi_gpio_port_handle *port1;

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
	static struct capi_gpio_pin rst;       /* static: the pin outlives the call */
	int ret = 0;

	if (!port1)
		ret = capi_gpio_port_init(&port1, &port1_cfg);
	if (ret)
		return ret;
	rst.port_handle = port1;
	rst.number = PMOD_RESET_PIN;
	ret = capi_gpio_pin_set_raw_value(&rst, CAPI_GPIO_LOW);    /* LOW before it is an output */
	if (!ret)
		ret = capi_gpio_pin_set_direction(&rst, CAPI_GPIO_OUTPUT);
	if (ret)
		return ret;
	capi_wait_ms(1);
	ret = capi_gpio_pin_set_raw_value(&rst, CAPI_GPIO_HIGH);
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

Never drive many GPIO pins at once: a test that drove every free pin high put a MAX78000FTHR in a
reset loop. Drive only the pins in the table above.

## Pmod drivers

Details, code, expected readings and the temperature problem are in the drivers' READMEs in
no-OS-click (`drivers/adc-dac/ad5592r`, `drivers/accel/adxl355`).

## Troubleshooting

| Symptom | Cause and fix |
|---|---|
| Console shows only `*` characters, or nothing after a replug | Seen as a DAPLink bug on the MAX78000FTHR, not reported on this board. If it happens: unplug the board's USB cable, wait 5 s, plug it back in. Do not change the baud rate or the code |
| ADXL355 IDs read `0x00`/`0xFF` | Pmod not in P6, or not seated; P5 not on 3V3 |
| Board reset-loops after a GPIO change | Too many pins driven at once; drive only the Pmod pins above |
| Flash fails or the board stays silent after a flash | The image was built for the other board: check the name printed on the board |
