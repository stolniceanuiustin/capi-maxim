---
name: datax-capi-maxim
description: Build, flash and run a CAPI console app that prints the values of the Pmod (or an app made to what the user asks) on a Maxim MAX78000FTHR or MAX32655FTHR, with an EVAL-ADXL355-PMDZ or EVAL-AD5592R-PMDZ Pmod, on the console or as an IIO device read with libiio. The board and Pmod facts (wiring, pins, SPI mode, required setup, expected readings, validated combinations) come from READMEs in capi-maxim and no-OS-click. Use it when the datax-no-os skill sends you here after the user picked Maxim. Do NOT use it on its own: start with datax-no-os, which asks the family first and holds the output contract and the serial-log console viewer.
license: Apache-2.0
compatibility: Linux host (arm64 or x86-64) with a CAPI workspace ($CAPI_WORKSPACE) holding capi, capi-maxim, no-OS-click and the Maxim MSDK, plus the Arm GNU toolchain, cmake, ninja and the ADI OpenOCD; for the IIO app also libiio's CAPI port ($CAPI_WORKSPACE/libiio) and libiio 1.x host tools. Needs the datax-no-os skill installed next to it. Needs no network access.
metadata:
  displayName: "Maxim MAX78000FTHR / MAX32655FTHR with Pmods, CAPI and IIO (ADI DataX™)"
  program: datax
  version: "1.2.0"
  home: "capi-maxim/skills/datax-capi-maxim"
  owner: "@stolniceanuiustin"
  maintainers: "@stolniceanuiustin @Nicolae-daniel-Deaconescu_adi"
---

# Maxim MAX78000FTHR and MAX32655FTHR: Pmods

Goal: the user says what they want ("print the acceleration", "set the DAC to 1 V and read it
back", "blink the LED when it tilts", "read the accelerometer with iio_info"); you **write that
application yourself**, build it, flash it, and show it running. No finished app ships with this
skill. There are two kinds of app:

- **Console app** (the default): prints the Pmod's values on the board's console, read with
  `serial-log`. The user is not asked what to build: this is what you build, unless their request
  names something else.
- **IIO app**: serves the Pmod's part to libiio clients (`iio_info`, `iio_attr`, Scopy) over the
  console UART. For both Pmods: the **EVAL-ADXL355-PMDZ** and the **EVAL-AD5592R-PMDZ** have an
  IIO device in no-OS-click (`feature/iio`). Build the IIO app **only when the user
  chose it or named IIO, libiio, `iio_info`, `iio_attr` or Scopy**; never go on to it by yourself.

This skill holds the steps only. Every fact about a board or a Pmod (the hat and its jumpers, the
pins, the SPI mode, the required setup, the critical code, expected readings, what has been run
on hardware and every pitfall found so far) is in a README in the repos. Read them before writing
code, and follow them where they say a detail matters:

| Choice | README |
|---|---|
| MAX78000FTHR | `$CAPI_WORKSPACE/capi-maxim/boards/max78000fthr/README.md` |
| MAX32655FTHR | `$CAPI_WORKSPACE/capi-maxim/boards/max32655fthr/README.md` |
| EVAL-ADXL355-PMDZ | `SKILL_DIR/assets/apps/adxl355/README.md` |
| EVAL-AD5592R-PMDZ | `SKILL_DIR/assets/apps/ad5592r/README.md` |

Below, `BOARD_README` is the chosen board's README and `PMOD_README` the chosen Pmod's.

Assume the user is not an experienced embedded developer: before each
step say in one plain sentence what it does, name the exact cable, jumper or connector, show
the commands you run, and report outcomes rather than raw output. The only questions are the
configuration (1). Tell the user the physical setup once, in one message (2), and carry on as if
it is done: the checks show when it is not, and then you tell the user what to change.

`SKILL_DIR` is this skill's folder (normally `~/.claude/skills/datax-capi-maxim`). The `datax-no-os`
skill sent you here; the output contract and the `serial-log` console viewer are defined in it
(its `SKILL.md`, installed next to this skill).
The workspace `WS` is `$CAPI_WORKSPACE`. The console viewer is the `serial-log` command (an
alias for `SKILL_DIR/../datax-no-os/scripts/serial-log.sh`): it shows the board console in the user's own
terminal and appends it to `~/serial.log`, which you read.

## Output contract

Use the contract line from the `datax-no-os` skill: `ADI DATAX CAPI: READY - <family> <board> <app>, <one reading line>` or `ADI DATAX CAPI: INCOMPLETE - <first step that failed or was skipped>`.

READY only when the app was built and flashed in this run, and either the console showed the check
that `PMOD_README` names (an ID check or a register read-back) passing, followed by live readings
(console app), or `iio_info` listed the IIO device `PMOD_README` names ("IIO device") with its
channels and an `iio_attr` `raw` read gave a value (IIO app).

## 1. Ask which hardware

Ask both as multiple-choice questions, **every run**, even when the user already named a
board or a Pmod. Ask them **one at a time**, each in its own call of the multiple-choice feature with a single
question: a call with several questions ends with a review-and-submit step, and nobody should have
to confirm. When the last answer arrives, start working at once: no recap of the answers, no "shall
I start?", no confirmation. Use your harness's multiple-choice feature with exactly
these options and do not ask in free text; if it has none, show each list numbered and ask for the
number:

1. **Board:** `MAX78000FTHR`, `MAX32655FTHR`. Do not try to detect the board. Add the hint from
   the "Identify the board" section of both board READMEs to the question.
2. **Pmod:** `EVAL-ADXL355-PMDZ (accelerometer)`, `EVAL-AD5592R-PMDZ (ADC/DAC)`.

Then read `BOARD_README` and `PMOD_README` in full. Their "Validated" sections list the board and
Pmod combinations that are known to work.

**Do not ask what the app should do.** Build the first idea in "App ideas" of `PMOD_README` (print
the values once a second on the console). If the user's request already says what the app should do
(a tilt angle, an LED, another range), build that instead, and a request that names IIO means the
IIO app: with either Pmod there is nothing more to ask.

## 2. Set up and check

Every build command needs the environment set in the same shell line, because shells that do not
load the login environment lack it:

```bash
: "${CAPI_WORKSPACE:?is not set}"; export CAPI_DIR=$CAPI_WORKSPACE/capi MAXIM_SDK_PATH=${MAXIM_SDK_PATH:-$CAPI_WORKSPACE/msdk}
```

Check these without a question to the user, and stop at the first one that fails, saying which
(the setup is incomplete; do not download anything):

- **Workspace:** `$CAPI_WORKSPACE` holds `capi`, `capi-maxim`, `no-OS-click` and `msdk`, and the
  four READMEs in the table above exist. `git -C $MAXIM_SDK_PATH describe --tags` says
  `v2024_10`.
- **Tools:** `arm-none-eabi-gcc`, `cmake` (3.27 or newer), `ninja`, and `openocd` resolving to
  `/usr/local/bin/openocd` (the ADI fork; `BOARD_README`, "Build and flash", says why).
- **IIO app only:** `$CAPI_WORKSPACE/libiio/capi` (libiio's CAPI port) exists, `iio_info -V`
  says libiio 1.x, and an Arm GNU toolchain release is first on `PATH` (its newlib has the 64-bit
  `PRI*` macros libiio needs; Debian's `gcc-arm-none-eabi` does not). Add to every build and flash
  command of an IIO app:

  ```bash
  export PATH=/opt/arm-gnu-toolchain/bin:$PATH   # where the Arm GNU toolchain release is installed
  export LIBIIO_DIR=$CAPI_WORKSPACE/libiio        # libiio's CAPI port; it contains capi/
  ```

  `arm-none-eabi-gcc --version` must then name the Arm release. Do not put this in the shell
  startup files: the console apps build with the system compiler.
- **Repos are read-only.** Do not edit `capi`, `capi-maxim`, `no-OS-click` or the MSDK, even to
  get past an error: they are shared and get refreshed, and every fix belongs in the app. If
  `git status --short` in one of them shows changes, tell the user.

**Tell the user the physical setup once, then assume it is done.** Send one message and carry on
without waiting for a reply. It opens with "Set the board up like this. I will carry on and tell
you if something does not answer." and then lists, numbered:

- every step of the "Pmods through the FTHR-PMD-INTZ hat" setup list in `BOARD_README`;
- the lines from the "Wiring" section of `PMOD_README` that apply to this app (for example the
  terminal line only for an app that reads a voltage);
- for an IIO app nothing about the serial port: you close the serial connection yourself in 6
  (and there is no `serial-log` line below).

Then check that the board is on USB, with the console pattern from `BOARD_README`, "USB and
console". One bounded wait that ends by itself:

```bash
for i in $(seq 30); do
  ls /dev/serial/by-id/ | grep -q -i '<console pattern>' && { echo "board on USB"; break; }
  sleep 2
  [ "$i" = 30 ] && echo "no board after 1 minute"
done
```

Resolve the entry with `readlink -f` to `<port>` (often `/dev/ttyACM0`, but not when another
board or probe is also plugged in), and take `<serial>`, the probe's serial: the long hex between
`CMSIS-DAP_` and `-if01` in the same entry. Every OpenOCD command below names it, so a second
board on the host is never flashed by mistake. With no board after a minute, tell the user "Plug
the board's USB cable into this computer", and wait again. With two matching entries, ask the
user which port their board is on (they can unplug it and see which entry goes), and use that
one.

For a console app, then tell the user, and carry on: "In a second terminal, type `serial-log` (it finds the port by
itself; with two boards plugged in, `serial-log <port>` with the resolved path, for example
`serial-log /dev/ttyACM0`) and leave it running. Close any other serial
terminal on that port: two readers split the text." If their terminal says
`serial-log: command not found`, they run `SKILL_DIR/../datax-no-os/scripts/serial-log.sh` with the full
path. Do not open the serial port yourself. You find out whether it is running from the log in 6.

## 3. Write the app

Read `SKILL_DIR/assets/apps/README.md` (folder, build files, start and end of `main.c`, the
pitfalls). From **both** board READMEs take the "Pmod pin file for a CAPI app" and any
`CMakeLists.txt` block they give, so the same app builds for either board. From `PMOD_README`
take the driver lines, the required setup and the critical code. Then write the app in a **new
folder** `$CAPI_WORKSPACE/<app>/`, for example `capi-adxl355-tilt`. The folder must sit there,
because its CMake finds no-OS-click as `../no-OS-click`. If the folder already exists, ask whether
to overwrite it (yes or no).

Write the app the user asked for, not the default, but keep what `PMOD_README` marks as required
(for example a reset pulse, the SPI mode, the ID or read-back check printed next to its expected
value) and the loop that keeps printing (also on failure). Use only the pins the READMEs name.

**IIO app.** Same folder layout, pin files and board blocks, with these changes from
`PMOD_README` ("IIO device": required setup and critical code) and `assets/apps/README.md` ("IIO
app"): the driver's `.c` and `iio/*.c` as sources, libiio's CAPI port linked, the `libiio` package
in `module.yml`, and a `main()` with no `capi_stdio_init()` and no `printf` that ends with
`return iiod_uart_run(uart, NULL);`.

## 4. Build

```bash
: "${CAPI_WORKSPACE:?is not set}"; export CAPI_DIR=$CAPI_WORKSPACE/capi MAXIM_SDK_PATH=${MAXIM_SDK_PATH:-$CAPI_WORKSPACE/msdk}
cd $CAPI_WORKSPACE/<app>
cmake --fresh -G Ninja -S . -B build-maxim/<board> -DPLATFORM=maxim -DBOARD=<board> -DTARGET=<target> -DUSE_VENDOR_TOOLCHAIN=OFF
cmake --build build-maxim/<board>
```

`<board>` and `<target>` are in `BOARD_README`, "Build and flash". Always use `--fresh`: an old
build folder keeps its old compiler and OpenOCD. Check that the configure output says
`Detected Maxim MCU: <target>` and `Flash targets: ... (/usr/local/bin/openocd)`. If the build
fails, read the first error and fix **your** files: the "Troubleshooting" tables in both READMEs
and the "Pitfalls" in `assets/apps/README.md` list the known ones. Then build the other board too,
so the app stays portable; say that build was not run.

## 5. Flash

Flashing overwrites the program on the board, as the user asked by choosing a board and a Pmod:

```bash
openocd -f build-maxim/<board>/openocd.cfg -c "adapter serial <serial>" \
        -c "program build-maxim/<board>/<project>.elf verify reset exit"
```

`<project>` is the name in the app's `project()` call (underscores, e.g. `capi_ad5592r_voltages`).

Not `cmake --build ... --target flash`: it names no probe (`BOARD_README`, "Build and flash", "Two
boards on one host"). A good flash prints `CMSIS-DAP: Serial# = <serial>` and `** Verified OK **`,
and no `Error`. For an error, look it up in
`BOARD_README` ("USB and console", "Troubleshooting"). An image built for the other board fails
or leaves a silent board: check the board name against the user's answer in 1.

## 6. Show it working

**IIO app.** The IIO client opens the board's port, so nothing else may read it. Close the serial connection
yourself first, without asking the user: `bash SKILL_DIR/../datax-no-os/scripts/free-port.sh <port>`
(it pauses the user's `serial-log` and closes any other serial reader; it must print `port free`).
Reset the board (`openocd -f build-maxim/<board>/openocd.cfg -c "adapter serial <serial>" -c "init; reset run; shutdown"`),
then read with one bounded command that retries, because the first call after a flash or reset often times out (`<port>` is the
`readlink -f` path from 2; globs in a URI are not expanded):

```bash
URI=serial:<port>,<baud>,8n1                      # <baud> from BOARD_README, "USB and console"
for i in $(seq 6); do
  iio_info -u $URI > /tmp/iio.out 2>&1 && { echo "iio ok"; break; }
  sleep 5
  [ "$i" = 6 ] && echo "no answer after 30 seconds"
done
cat /tmp/iio.out                                  # compare with PMOD_README, "IIO device"
iio_attr -u $URI -c <device> <channel> raw        # one reading, e.g. adxl355 accel_z
```

These commands only read: never give `iio_attr` a value to write unless the user asks. Show the
device and channels and one converted value ((raw + offset) × scale), and say what it means. On
"no answer after 30 seconds", or `0 devices`, go to 7. Then prompt the user to open Scopy: follow
"Show an IIO device in Scopy" in the `datax-no-os` skill with the same `<port>`, `<baud>`, `<device>`
and `<channel>` (the device has no buffer: the Debugger and the Data Logger).

**Console app.** If `~/.serial-log.pause` exists (an earlier IIO run paused the user's `serial-log`),
remove it: `rm -f ~/.serial-log.pause`. Leave the `serial-log` window from 2 running while you flash and reset (`BOARD_README`, "USB and
console", says whether the console survives a flash). Do not open the port yourself. You read
the result from `~/serial.log`; the user does not report it.

1. Note where the log ends: `wc -l < ~/serial.log > /tmp/serial.mark`.
2. Tell the user: "I am restarting the app so you see its start-up on the console." Run the
   reset yourself (a command, not a button press, so the banner is not missed), then wait for
   console lines with one bounded command that only looks at lines written after the mark:

   ```bash
   N=$(cat /tmp/serial.mark)
   openocd -f build-maxim/<board>/openocd.cfg -c "adapter serial <serial>" -c "init; reset run; shutdown" >/dev/null 2>&1
   for i in $(seq 15); do
     tr -d '\r' < ~/serial.log | tail -n +$((N + 1)) | grep -a -q . && { echo "console active"; break; }
     sleep 2
     [ "$i" = 15 ] && echo "no console lines after 30 seconds"
   done
   ```
3. On "console active", wait about 5 seconds and read the new lines once:

   ```bash
   N=$(cat /tmp/serial.mark)
   tr -d '\r' < ~/serial.log | tail -n +$((N + 1)) | tail -25
   ```

   Use `tr -d '\r'`, never `tr -d "^M"` (that deletes every `^` and `M`).
4. Show the user a few lines and say what they mean (healthy output is in `PMOD_README`, "Healthy
   output"). Judge for yourself whether it worked, and report what the console showed, not what
   you expected. On "no console lines after 30 seconds", go to 7, tell the user the fix and run
   the step again with the same mark; do not open the port. Then tell the user the check they can
   see, from `PMOD_README` ("App ideas").

At the end, tell the user the console stays on in their `serial-log` window, and that
`tio -b <baud> <port>` works too (the baud rate is in `BOARD_README`; quit with Ctrl-t then q)
once `serial-log` is stopped.

## 7. If something fails

Say the most likely fix as an instruction, then run the same check or wait again and carry on with
what it shows. Give the next fix to try if that does not work.

| Symptom | Where to look |
|---|---|
| Console shows odd characters, or nothing after a replug | `BOARD_README`, "Troubleshooting" |
| Console silent, flash worked | `serial-log` not running, or the port wrong (two boards or probes): resolve it again. Or the app hung: see "SPI with capi-maxim" in `BOARD_README` |
| The Pmod's ID or read-back check fails | `PMOD_README`, "Troubleshooting", then the setup list in `BOARD_README` |
| Build error | "Troubleshooting" in both READMEs, "Pitfalls" in `assets/apps/README.md` |
| IIO: `iio_info` times out | A `serial-log` or other terminal still holds the port; the wrong port; no reset after the flash. Then the app: a `printf` or `capi_stdio_init()` left in it breaks the protocol |
| IIO: `0 devices` | The part did not answer: `PMOD_README`, "IIO device" and "Troubleshooting" |
| IIO: `expected ')' before 'PRIu64'` | The system compiler was used: put the Arm GNU toolchain first on `PATH` (2) and configure with `--fresh` |
| Configure prints `cloning` | A repo is missing from the workspace: the setup is incomplete (2) |
| Board reset-loops after a GPIO change | `BOARD_README`, "GPIO": drive only the pins the READMEs name |

## 8. Report

Start with the output contract line, then:

- The board, the Pmod, what the app does, and its folder.
- The build line and result for the board used, and whether the other board's build passed.
- Whether it was flashed, and a few console lines (ID or read-back check, then readings), or for
  an IIO app the `iio_info` device line and one reading with what it means.
- What was not done in this run (for example the other board's flash, or Scopy if the user did not
  open it), and any wrong reading you saw.
- Anything that looks wrong in capi-maxim or no-OS-click (code or README), as a proposed change;
  do not apply it.

## Fallback

- A prerequisite in 2 is missing: say which one and stop. Do not install, clone or pull anything.
- The Pmod never answers after the fixes in 7: report `INCOMPLETE` with the step and the last
  console lines. Never invent a reading.

## Limitations

- Only the MAX78000FTHR and MAX32655FTHR, through the Pmod hat their READMEs describe, and only
  the EVAL-ADXL355-PMDZ and EVAL-AD5592R-PMDZ, one Pmod at a time.
- Needs the user at the board for the hat, the Pmod, the jumpers and USB replugs; it assumes the
  setup is done and finds out from the checks.
- The validated board and Pmod combinations are in each README's "Validated" section; whether to
  use a no-OS-click driver or the Pmod's own register code is in `PMOD_README`.
- Expects the CAPI workspace layout (`capi`, `capi-maxim`, `no-OS-click`, the MSDK) with its
  environment variables set in the login shell.
- Reads `~/serial.log` and device listings itself; it does not open the serial port (only the IIO
  client does, after it has closed the serial connection with `free-port.sh`), and for a console app
  it relies on the user running `serial-log`.
- IIO with the EVAL-ADXL355-PMDZ and the EVAL-AD5592R-PMDZ, attribute-only (no buffer, no
  streaming). The no-OS-click IIO example itself has no Maxim
  preset: the IIO app is written like the console app.
