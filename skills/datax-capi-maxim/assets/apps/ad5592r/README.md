# EVAL-AD5592R-PMDZ: 8-channel ADC, DAC and GPIO

Read `../README.md` first (folder, build files, board pins, start and end of `main.c`, pitfalls). Driver: no-OS-click `drivers/adc-dac/ad5592r` (headers `ad5592r.h`,
`ad5592r-base.h`). Sources: **only `ad5592r.c` and `ad5592r-base.c`** (`ad5593r.c` is the I2C
part). In CMakeLists.txt:

```cmake
set(AD5592R_DIR "${NO_OS_CLICK_DIR}/drivers/adc-dac/ad5592r")
# <driver sources>: "${AD5592R_DIR}/ad5592r.c" "${AD5592R_DIR}/ad5592r-base.c"
# <driver dir>:     "${AD5592R_DIR}"
```

## The Pmod

- 12-pin SPI Pmod: 1 CS, 2 MOSI, 3 MISO, 4 SCLK, 5/11 GND, 6/12 3.3 V, 7 IO16, **8 RESET (active
  low)**, 9 RDY, 10 IO12. Green LED DS1 shows power. JP1 (VREF) as shipped works with the internal
  2.5 V reference.
- Terminal blocks: **P3** has CH3, CH2, CH1, CH0, GND, VDD; **P2** has VREF, GND, CH7, CH6, CH5,
  CH4. Each channel CH0..CH7 can be an ADC input, a DAC output, both, or a GPIO.
- Use the **0 to VREF** range (0 to 2.5 V) for the ADC and the DAC. The 0 to 2×VREF range cannot
  go above the chip's 3.3 V supply here.
- There is no ID register.

## Required setup (bench, both boards)

1. `board_pmod_reset_pulse()` **before** anything else on the SPI bus. Without it the chip stays in
   reset and every read is 0.
2. SPI **mode 1** (`CAPI_SPI_MODE_1`), 1 MHz, GPIO CS. The datasheet, no-OS and Linux use mode 2,
   which does not work here (`../README.md`, "Pitfalls"); mode 1 samples on the same edge. Say why in a
   comment in `main.c`.
3. Init:

   ```c
   struct ad5592r_init_param param = {
   	.int_ref = true,
   	.spi_dev = &spi_dev,
   	.adc_range = ZERO_TO_VREF,
   	.dac_range = ZERO_TO_VREF,
   	/* .channel_modes[n] = CH_MODE_ADC / CH_MODE_DAC / CH_MODE_DAC_AND_ADC /
   	 *                     CH_MODE_GPI / CH_MODE_GPO; unlisted channels stay CH_MODE_UNUSED */
   };
   struct ad5592r_dev *dev = NULL;
   ret = ad5592r_init(&dev, &param);
   ```

4. **Prove the chip answers.** `ad5592r_init()` returns 0 even when nothing is connected (it only
   writes, and its own check compares zeros). Read `AD5592R_REG_ADC_EN` with `ad5592r_reg_read()`
   and keep it (init set it from the channel modes), write `0x5A`, read it back, compare the low
   byte, print `ADC_EN write 0x5A, readback 0x%04X  <-- AD5592R answers` (or `(no answer)`), then
   write the kept value back. Do **not** use the PULLDOWN register for this: the chip reports a
   pull-down on every unused pin, so it reads `0xFF` whatever was written.

Wrong read-backs and what they mean (bench): `0x0000` in modes 2 and 3, a constant `0x00FF` or
`0x007F` in modes 1 and 0 without the reset pulse: the chip is not listening. `0x2D` for `0x5A`:
mode 0, one bit late.

## Reading and writing (from the driver)

- `ad5592r_read_adc(dev, chan, &v)`: one conversion. The result carries its channel in bits
  15:12 and the code in bits 11:0. Check `(v >> 12) == chan`, then `code = v & 0x0FFF`.
  mV = code × 2500 / 4096. The channel must be in `CH_MODE_ADC` or `CH_MODE_DAC_AND_ADC`.
- `ad5592r_multi_read_adc(dev, mask, values)`: one conversion of each channel in `mask`, results
  in channel order, each with its channel in bits 15:12.
- `ad5592r_write_dac(dev, chan, code)`: 12-bit code, code = mV × 4096 / 2500, at most 4095. The
  channel must be in `CH_MODE_DAC` or `CH_MODE_DAC_AND_ADC`.
- `CH_MODE_DAC_AND_ADC` on one channel reads back its own DAC output, with no wire: a quick DAC
  check. A DAC on one channel wired to an ADC on another is the check the user can see.
- GPIO: `ad5592r_gpio_set(dev, chan, value)`, `ad5592r_gpio_get(dev, chan)` (returns the level),
  on channels in `CH_MODE_GPO` / `CH_MODE_GPI`.

Check the readings against what the user applied to the pins.

## Temperature (bench)

`ad5592r_read_adc(dev, AD5592R_TEMPERATURE_CHANNEL, &v)` (channel 8; the driver waits the track
time). With the 0 to VREF range and VREF = 2.5 V:

```c
/* datasheet, Temperature Indicator */
T_celsius = 25 + (code - 819) / 2.654
```

Healthy: codes 826..832, about 27..30 °C at room temperature.

**MAX32655FTHR: about 1 in 10 single conversions is wrong (bench).** Codes near 463..466 or
841..849 instead of about 829, with the channel bits still 8. SPI is clean (0 errors in 4000
read-back cycles), and the track wait, SPI speed, ADC buffer, gap between conversions and the
state of the unused Pmod pins made no difference. The cause is not known. Take the **median of 9**
conversions per printed value, and say in a code comment and in the report that this hides a
known, unexplained error. On the MAX78000FTHR about 30 single readings were all 830..832, too few
to say it has none: use the median there too. Treat ADC readings on the I/O pins the same way
until they are shown to be clean.

## Critical code in `src/main.c`

Default app: folder `capi-ad5592r-temp`, banner `*** capi-ad5592r-temp: EVAL-AD5592R-PMDZ ***`.
**By default it shows all eight channels CH0..CH7 as ADC inputs (in mV) and the temperature, once
a second.** Run on both boards (bench, MAX78000FTHR).

Conversion and the median of 9 for any channel, pins 0..7 and the temperature (channel 8) alike
(see the MAX32655FTHR note above):

```c
static float ad5592r_code_to_celsius(uint16_t code)
{
	return 25.0f + ((float)code - 819.0f) / 2.654f;     /* 0 to VREF range, VREF 2.5 V */
}

#define ADC_SAMPLES 9
#define NUM_PINS    8
static int read_adc_median(struct ad5592r_dev *dev, uint8_t chan, uint16_t *median)
{
	uint16_t c[ADC_SAMPLES], v;
	int ret;

	for (int i = 0; i < ADC_SAMPLES; i++) {
		ret = ad5592r_read_adc(dev, chan, &v);
		if (ret)
			return ret;
		if ((v >> 12) != chan)                           /* channel number in bits 15:12 */
			return -EIO;
		v &= 0xFFF;
		int j = i;                                       /* insertion sort */
		while (j > 0 && c[j - 1] > v) { c[j] = c[j - 1]; j--; }
		c[j] = v;
	}
	*median = c[ADC_SAMPLES / 2];
	return 0;
}
```

Add `#include "ad5592r.h"` and `#include <errno.h>`. Setup, after the banner in the shared start in
`../README.md`. The order is: reset pulse, chip select, SPI controller, then the driver (mode 1,
1 MHz, GPIO CS, **all eight pins as ADC inputs**):

```c
struct ad5592r_dev *dev = NULL;
uint16_t adc_en = 0, readback = 0, code = 0;

ret = board_pmod_reset_pulse();
printf("Pmod RESET pulse: %d\r\n", ret);
if (!ret)
	ret = board_pmod_cs_get(&cs);
if (!ret)
	ret = capi_spi_init(&spi, &board_pmod_spi_cfg);
if (ret)
	goto halt;

struct capi_spi_device spi_dev = {
	.controller = spi,
	.max_speed_hz = 1000000,
	.mode = CAPI_SPI_MODE_1,          /* why not mode 2: see "Required setup" */
	.cs_gpio = &cs,
	.cs_gpio_num = 1,
};
struct ad5592r_init_param param = {
	.int_ref = true, .spi_dev = &spi_dev, .adc_range = ZERO_TO_VREF, .dac_range = ZERO_TO_VREF,
};
for (int ch = 0; ch < NUM_PINS; ch++)
	param.channel_modes[ch] = CH_MODE_ADC;

ret = ad5592r_init(&dev, &param);
printf("ad5592r_init: %d\r\n", ret);
if (ret)
	goto halt;

/* the chip has no ID register: prove it answers by writing a register and reading it back.
 * Keep ADC_EN (init set it from the channel modes) and put it back afterwards: writing 0
 * would switch the eight ADC inputs off. */
ret = ad5592r_reg_read(dev, AD5592R_REG_ADC_EN, &adc_en);
if (!ret)
	ret = ad5592r_reg_write(dev, AD5592R_REG_ADC_EN, 0x5A);
if (!ret)
	ret = ad5592r_reg_read(dev, AD5592R_REG_ADC_EN, &readback);
if (!ret && (readback & 0xFF) != 0x5A)
	ret = -EIO;
printf("ADC_EN write 0x5A, readback 0x%04X%s\r\n", readback,
       ret ? "  (no answer: check wiring and SPI mode)" : "  <-- AD5592R answers");
if (!ret)
	ret = ad5592r_reg_write(dev, AD5592R_REG_ADC_EN, adc_en);
if (ret)
	goto halt;
```

Print loop: the eight pins on one line (mV = code x 2500 / 4096), then the temperature.
`printf` has no float support here, so print tenths by hand, with the sign printed separately:

```c
while (1) {
	printf("ADC mV:");
	for (int ch = 0; ch < NUM_PINS; ch++) {
		ret = read_adc_median(dev, ch, &code);
		if (ret)
			printf("  CH%d err%d", ch, ret);
		else
			printf("  CH%d %4u", ch, (unsigned)((uint32_t)code * 2500 / 4096));
	}
	printf("\r\n");

	ret = read_adc_median(dev, AD5592R_TEMPERATURE_CHANNEL, &code);
	if (ret) {
		printf("temperature read failed (%d)\r\n", ret);
	} else {
		float t = ad5592r_code_to_celsius(code);
		int t10 = (int)(t * 10.0f + (t < 0 ? -0.5f : 0.5f));
		int a10 = t10 < 0 ? -t10 : t10;

		printf("temp code %u -> %s%d.%d C\r\n", code, t10 < 0 ? "-" : "", a10 / 10, a10 % 10);
	}
	capi_wait_ms(1000);
}
```

Needs `<errno.h>` for `-EIO`. For other apps (a DAC output, GPIO, only some channels) keep the reset
pulse, the mode, the read-back check and the loop that keeps printing; a channel read as an ADC
must be in `CH_MODE_ADC` or `CH_MODE_DAC_AND_ADC`.

## App ideas

- **Default:** all eight channels as ADC inputs in mV, plus the temperature, once a second.
- A DAC output on one channel wired to an ADC input on another (the check the user can see).
- GPIO: an output on one pin and an input on another.

## Healthy output

```
*** <app>: EVAL-AD5592R-PMDZ ***

Pmod RESET pulse: 0
ad5592r_init: 0
ADC_EN write 0x5A, readback 0x005A  <-- AD5592R answers
ADC mV:  CH0   15  CH1   14  CH2   17  CH3   15  CH4   18  CH5   17  CH6   15  CH7   15
temp code 825 -> 27.3 C
```

Unconnected pins are floating inputs: they read a few to some tens of mV (about 8..20 mV on the
bench), which is not a measurement. Apply a known voltage (0 to 2.5 V) to one terminal and check
that its channel follows. The terminals are P3 (CH3, CH2, CH1, CH0) and P2 (CH7, CH6, CH5, CH4);
keep the voltage within 0 to 2.5 V.

## Validated

| Board | App | Validated |
|---|---|---|
| MAX78000FTHR | console: RESET pulse, read-back check, temperature, ADC on the input pins, DAC, GPIO | yes |
| MAX32655FTHR | console: RESET pulse, read-back check, temperature, ADC on the input pins, DAC, GPIO | yes |

| MAX78000FTHR | IIO (`iio_info`, `iio_attr`): 8 ADC pins and `temp` | yes (bench, 2026-12-03; Scopy not confirmed) |
| MAX32655FTHR | IIO | builds, not run |

## IIO device

no-OS-click has the IIO device (`drivers/adc-dac/ad5592r/iio/iio_ad5592r.c`, branch `feature/iio`,
commit "drivers: adc-dac: ad5592r: Add the IIO device"). It serves the chip to libiio clients
(`iio_info`, `iio_attr`, Scopy) over the console UART.

| Item | Value |
|---|---|
| Device name | `ad5592r` (`ad5593r` for the I2C part) |
| Channels | `voltage0`..`voltage7`: an input channel for each pin in `CH_MODE_ADC` / `CH_MODE_DAC_AND_ADC`, an output channel for each in `CH_MODE_DAC` / `CH_MODE_DAC_AND_ADC`; and `temp` |
| Attributes | `raw`, `scale` (mV per code, 0.610351562 at 0 to 2.5 V), no `offset` for the pins; `temp` has `raw`, `scale` (376.79 milli °C per code) and `offset` (-752.65). A pin's `raw` is a new conversion; an output's `raw` is writable (0 to 4095) |
| Value | pin: raw x scale = mV; temp: (raw + offset) x scale = milli °C |
| Buffer | None: attribute-only |

### Required setup in an IIO app

1. The same start as the console app (reset pulse, chip select, SPI controller, mode 1, 1 MHz), and
   `ad5592r_init()` with the pins' modes set: **a pin that is not in an ADC or DAC mode has no
   channel**. The default is all eight pins as `CH_MODE_ADC`.
2. `iio_ad5592r_register(&iio, dev)` with a **static** `struct iio_capi_device`. `param`, `spi_dev`
   and `cs` must be static too (the device keeps pointers to them).
3. **No `capi_stdio_init()` and no `printf`**; the last line of `main()` is
   `return iiod_uart_run(uart, NULL);`, also when the init failed (the client then sees 0 devices).
4. There is no read-back check in the app (it cannot print). A chip that does not answer reads 0
   on every pin, and `iio_info` still lists the device: check the `raw` values.
5. Build: `ad5592r.c`, `ad5592r-base.c` and `iio/*.c` as sources, this folder and `iio/` as include
   directories, and libiio's CAPI port linked, as in `../README.md`, "IIO app". Folder
   `capi-ad5592r-iio`, built with the Arm GNU toolchain first on `PATH` and `LIBIIO_DIR` set.

### Critical code in an IIO app's `src/main.c`

```c
#include "ad5592r.h"
#include "iiod_uart.h"
#include "iio_ad5592r.h"

	static struct capi_gpio_pin cs;
	static struct capi_spi_device spi_dev;          /* controller, 1 MHz, CAPI_SPI_MODE_1, cs_gpio = &cs */
	static struct ad5592r_init_param param;
	static struct iio_capi_device ad5592r_iio;
	struct ad5592r_dev *dev = NULL;

	param.int_ref = true;
	param.spi_dev = &spi_dev;
	param.adc_range = ZERO_TO_VREF;
	param.dac_range = ZERO_TO_VREF;
	for (int ch = 0; ch < 8; ch++)
		param.channel_modes[ch] = CH_MODE_ADC;

	ret = ad5592r_init(&dev, &param);
	if (!ret)
		ret = iio_ad5592r_register(&ad5592r_iio, dev);
	return iiod_uart_run(uart, NULL);               /* last line, does not return */
```

### Expected readings

- `iio_info -u serial:<port>,115200,8n1` lists one device, `ad5592r`, with 9 channels (8 pins and
  `temp`).
- Open pins read a few to some tens of mV (raw about 30 to 110, mV = raw x 0.61): not a
  measurement. `temp` raw about 825 (about 27 °C).
- **Single conversions are not filtered.** An occasional wrong value is the known, unexplained
  error of "Temperature (bench)" above: bench, one `temp` raw of 651 (about -38 °C) among about
  25 reads of 825..839. Read again before suspecting the wiring; the console app hides it with a
  median of 9.
