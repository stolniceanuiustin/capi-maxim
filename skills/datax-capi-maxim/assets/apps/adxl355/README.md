# EVAL-ADXL355-PMDZ: 3-axis accelerometer

Read `../README.md` first (folder, build files, board pins, start and end of `main.c`, pitfalls).

**Driver:** no-OS-click has an ADXL355 driver (`drivers/accel/adxl355`, with an IIO device). The IIO
app uses it. For a console app use the register code below, which is what the bench setup ran.
Use the driver in a console app only if the user asks for it: its `.c` files are then
`<driver sources>` and its folder is `<driver dir>` in `CMakeLists.txt`; follow its header.

## The Pmod

- 12-pin SPI Pmod (schematic 02_043217 rev B): 1 CS, 2 MOSI, 3 MISO, 4 SCLK, 5/11 GND, 6/12 VCC,
  **7 INT1, 9 INT2, 10 DRDY**, 8 not connected. So no reset pulse is needed. Through the hat:
  INT1 = Feather D13, INT2 = D11, DRDY = D10 (pins in `../README.md`). The apps here do not use INT1, INT2 or DRDY.
- SPI **mode 0** (`CAPI_SPI_MODE_0`), 1 MHz, GPIO CS **(bench, MAX78000FTHR)**.

## SPI access (bench)

The first byte is `(reg << 1) | 1` to read, `(reg << 1)` to write. Reads auto-increment, so one
transfer reads a block. Use a full-duplex `capi_spi_transceive()` with `tx_size == rx_size == n + 1`
and drop reply byte 0 (`capi_spi_read_command()` hangs, see `../README.md`):

```c
static int adxl_read(struct capi_spi_device *d, uint8_t reg, uint8_t *buf, uint16_t n)
{
	uint8_t tx[16] = { (uint8_t)((reg << 1) | 1) }, rx[16];   /* n <= 15 */
	struct capi_spi_transfer t = { .tx_buf = tx, .rx_buf = rx, .tx_size = n + 1, .rx_size = n + 1 };
	int ret = capi_spi_transceive(d, &t);

	for (uint16_t i = 0; i < n; i++)
		buf[i] = rx[i + 1];
	return ret;
}

static int adxl_write(struct capi_spi_device *d, uint8_t reg, uint8_t val)
{
	uint8_t tx[2] = { (uint8_t)(reg << 1), val };
	struct capi_spi_transfer t = { .tx_buf = tx, .tx_size = 2 };

	return capi_spi_transceive(d, &t);
}
```

## Registers (datasheet)

| Addr | Name | Use |
|---|---|---|
| 0x00, 0x01, 0x02 | DEVID_AD, DEVID_MST, PARTID | read **0xAD, 0x1D, 0xED** |
| 0x04 | STATUS | bit 0 DATA_RDY |
| 0x06, 0x07 | TEMP2, TEMP1 | 12-bit temperature: `((TEMP2 & 0x0F) << 8) \| TEMP1` |
| 0x08..0x10 | XDATA3..ZDATA1 | 3 bytes per axis, X then Y then Z |
| 0x28 | FILTER | bits 3:0 output rate: 0 = 4000 Hz, each step halves it, 10 = 3.906 Hz |
| 0x2C | RANGE | bits 1:0: 1 = ±2 g (reset value), 2 = ±4 g, 3 = ±8 g. Keep bits 7:2 (read, change, write) |
| 0x2D | POWER_CTL | bit 0 STANDBY (1 at reset), bit 1 TEMP_OFF, bit 2 DRDY_OFF. Write 0 to measure |
| 0x2F | RESET | write 0x52 for a soft reset |

Change FILTER and RANGE only in standby (before POWER_CTL = 0).

- Axis value, 20-bit two's complement:
  `v = (d[0] << 12) | (d[1] << 4) | (d[2] >> 4); if (v & 0x80000) v -= 0x100000;`
- Sensitivity: 256000 LSB/g at ±2 g, 128000 at ±4 g, 64000 at ±8 g. `mg = v * 1000 / 256000`
  fits in 32 bits; for m/s² compute mm/s² in `int64_t` (`v * 9807 / 256000`) and cast to `long`.
- Temperature: `T = 25 + (raw - 1885) / -9.05` °C (nominal). Print tenths with integers.

## Required setup (bench)

1. Read 3 bytes from 0x00 and print them **next to the expected values**:
   `IDs: AD=0x%02X (expect AD) MST=0x%02X (expect 1D) PART=0x%02X (expect ED)`. If they do not
   match, stop (keep printing the error).
2. Optional: soft reset (0x2F = 0x52, wait 10 ms), then RANGE and FILTER.
3. POWER_CTL = 0 (measure), then **wait 100 ms**: the first sample after leaving standby is all
   zeros (and the temperature reads 233 °C).
4. In the loop, read 9 bytes from 0x08 (and 2 from 0x06 for the temperature).

## Critical code in `src/main.c`

Default app: folder `capi-adxl355-demo`, banner `*** capi-adxl355-demo: EVAL-ADXL355-PMDZ ***`.
Use `adxl_read()` and `adxl_write()` from above, with these constants and conversion:

```c
#define REG_DEVID_AD   0x00 /* 0xAD */
#define REG_XDATA3     0x08
#define REG_POWER_CTL  0x2D /* bit 0: 1 = standby, 0 = measure */

static int32_t raw20(const uint8_t *p)   /* 20-bit two's complement */
{
	int32_t v = ((int32_t)p[0] << 12) | ((int32_t)p[1] << 4) | (p[2] >> 4);
	return (v & 0x80000) ? v - 0x100000 : v;
}
```

Locals and setup, after the shared start in `../README.md` (mode 0, 1 MHz, GPIO CS). Stop on a
wrong ID but keep printing:

```c
uint8_t id[3] = {0}, d[9];
struct capi_spi_device spi_dev = {
	.controller = spi, .max_speed_hz = 1000000, .mode = CAPI_SPI_MODE_0,
	.cs_gpio = &cs, .cs_gpio_num = 1,
};

ret = adxl_read(&spi_dev, REG_DEVID_AD, id, 3);
printf("IDs: AD=0x%02X (expect AD) MST=0x%02X (expect 1D) PART=0x%02X (expect ED)\r\n",
       id[0], id[1], id[2]);
if (ret || id[0] != 0xAD || id[1] != 0x1D || id[2] != 0xED) { ret = ret ? ret : -5; goto halt; }
printf("ADXL355 found\r\n");
adxl_write(&spi_dev, REG_POWER_CTL, 0x00);   /* measure */
capi_wait_ms(100);                          /* the first sample after standby is all zeros */
```

Print loop, at the default +-2 g range (256000 LSB/g). Integers only, no floating point:

```c
while (1) {
	ret = adxl_read(&spi_dev, REG_XDATA3, d, 9);          /* uint8_t d[9] */
	if (ret) {
		printf("read failed (%d)\r\n", ret);
	} else {
		int32_t x = raw20(d), y = raw20(d + 3), z = raw20(d + 6);
		printf("raw %ld %ld %ld  -> mg %ld %ld %ld\r\n", (long)x, (long)y, (long)z,
		       (long)(x * 1000 / 256000), (long)(y * 1000 / 256000), (long)(z * 1000 / 256000));
	}
	capi_wait_ms(1000);
}
```

For other apps (tilt, an LED on shake, another range or rate) keep the ID check, the 100 ms wait and
the loop that keeps printing.

## Healthy output (bench, MAX78000FTHR, board flat)

```
IDs: AD=0xAD (expect AD) MST=0x1D (expect 1D) PART=0xED (expect ED)
ADXL355 found
```

then one axis near ±1000 mg (9.8 m/s²), the other two near 0, |a| about 1 g, and about 27 °C.
Which axis reads 1 g depends on how the Pmod sits in the socket: say so, do not call it wrong.
Constant `0x00` or `0xFF` IDs: the chip is not answering (`SKILL.md`, 8).

## Validated

| Board | App | Validated |
|---|---|---|
| MAX78000FTHR | console: ID check and readings | yes |
| MAX32655FTHR | console: ID check and readings | yes |
| MAX78000FTHR | IIO: `iio_info`, `iio_attr`, Scopy | yes |
| MAX32655FTHR | IIO: `iio_info`, `iio_attr`, Scopy | yes |
