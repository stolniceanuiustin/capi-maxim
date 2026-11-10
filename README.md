# capi-maxim

The Maxim platform for [CAPI](https://github.com/analogdevicesinc/capi).
It implements the CAPI interfaces on the MSDK PeriphDrivers.

## CAPI setup

You need CMake 3.27+, Ninja, Python 3 and network access. Clone capi and this
repo into one workspace:

```bash
mkdir ~/workspace && cd ~/workspace
git clone https://github.com/analogdevicesinc/capi
git clone https://github.com/analogdevicesinc/capi-maxim.git
```

```bash
export CAPI_WORKSPACE=~/workspace
export CAPI_DIR=~/workspace/capi
```

An application uses this checkout. To use a checkout in a different
directory, set `CAPI_MAXIM_DIR`.

## Platform setup

Install `arm-none-eabi-gcc` with newlib (on macOS
`brew install --cask gcc-arm-embedded`). To flash, use ADI's OpenOCD from the
MSDK installer or CodeFusion Studio, not mainline (`-DOPENOCD_PATH=`). Get
MSDK:

```bash
git clone https://github.com/analogdevicesinc/msdk.git ~/workspace/msdk
export MAXIM_SDK_PATH=~/workspace/msdk
```

## Build and flash

This repository is the platform backend, not an application. Build an
application against it -- [capi-hello-world](https://github.com/analogdevicesinc/capi-hello-world)
is one -- and select a board with its preset:

```bash
cmake --preset <board>
cmake --build <build dir> --target flash
```

| Board | Chip | Interfaces |
|---|---|---|
| `max32655fthr` | MAX32655 | UART, GPIO, IRQ, SPI, I2C |
| `max32650fthr` | MAX32650 | UART, GPIO, IRQ |
| `max32660fthr` | MAX32660 | UART, GPIO, IRQ |
| `max32666fthr` | MAX32665 | UART, GPIO, IRQ |
| `max32670evkit` | MAX32670 | UART, GPIO, IRQ |
| `max32690fthr` | MAX32690 | UART, GPIO, IRQ |
| `max78000fthr` | MAX78000 | UART, GPIO, IRQ |
| `apard32690` | MAX32690 | UART, GPIO, IRQ, SPI |

## Notes

- The console is UART0 at 115200 8N1. On `max32660fthr` it is UART1.
- `apard32690` has no debugger. Use a MAX32625PICO or an SWD probe on P9.
- Timers, GPIO interrupts, async and DMA transfers, UART 9-bit mode and I2C
  target mode are not implemented.

## License

BSD-3-Clause.
