---
name: adi-datax-maxim-capi-bringup
description: Take a Debian or Ubuntu machine (native or WSL2) from nothing to a CAPI application built, flashed and printing on a Maxim microcontroller board (MAX78000FTHR, MAX32655FTHR, MAX32650FTHR, MAX32660FTHR, MAX32666FTHR, MAX32670EVKIT, MAX32690FTHR, AD-APARD32690-SL) - check for an installed Maxim SDK (MSDK) and have the user install it if missing, install only the host packages that are missing, clone capi, capi-maxim, capi-hello-world and no-OS, build capi-hello-world with the MSDK's toolchain, flash it with the MSDK's OpenOCD and read its console. Use when the user asks to set up CAPI for Maxim, build or flash a CAPI app on a Maxim board, use the MSDK with CAPI, or get a first CAPI hello world running on Maxim hardware. Do NOT use for Alif or STM32 boards, for Zephyr, for writing drivers, or for PMOD application code.
license: Apache-2.0
compatibility: Debian 12+ or Ubuntu 22.04+ on x86-64, native or WSL2. Needs the Maxim SDK (MSDK) Linux installer, downloaded and run by the user from analog.com. Needs network access (github.com, to clone the CAPI repos) and sudo on the host to install packages, add the user to the dialout and plugdev groups and install the debugger's udev rule. A Maxim board with its onboard or external CMSIS-DAP debugger connected over USB.
metadata:
  displayName: Maxim CAPI Bringup (ADI DataX™)
  program: datax
  version: "0.1.0"
  owner: "@stolniceanuiustin"
  maintainers: "@stolniceanuiustin"
---

# ADI DataX™ Maxim CAPI Bringup

Take a Linux machine and a connected Maxim board from "nothing installed" to "a CAPI app I
built runs on it". The compiler and OpenOCD come from the user's Maxim SDK (MSDK) install;
this skill does not download or install the MSDK itself. The machine and the checked-out
trees are the truth; this file only says where to look. Never guess a board name, chip target
or tool flag from memory: read it from the tree (`capi-maxim/boards/`, `capi-maxim/sdk/chips/`)
or the tool's `--help`.

Before each step, tell the user in one plain sentence what it does and why. Show the commands
you run; report outcomes, not raw output. Check before installing: if a piece is already
there and works, say so and move on. Ask before every install, clone and `sudo` command, and
wait for a yes. Change nothing outside the workspace, the packages, the user's groups and the
udev rule. Never change the MSDK install. Do not edit shell startup files; give the user the
lines to add if they want them.

## Output contract

The first line of the final answer is one of:

```
MAXIM CAPI BRINGUP: READY - <board>, app capi-hello-world, MSDK <path>, GCC <version>, OpenOCD <version>
MAXIM CAPI BRINGUP: INCOMPLETE - <the step that did not finish>
```

## Procedure

1. **Host.** Read `/etc/os-release` and `uname -m`. Supported: Debian 12+ or Ubuntu 22.04+,
   `x86_64` (the MSDK's Linux tools are x86-64 only). Anything else: say it is not covered and
   stop unless the user wants to try. WSL2 if `/proc/version` contains `microsoft`; note it
   for step 9.
2. **Board.** Ask the user which Maxim board they have (the name printed on it). List the
   folders in `capi-maxim/boards/` once it is cloned (step 5); until then, offer:
   `max78000fthr`, `max32655fthr`, `max32650fthr`, `max32660fthr`, `max32666fthr`,
   `max32670evkit`, `max32690fthr`, `apard32690`. Tell the user which are tested (see
   Limitations). A board that is not in the tree is not supported: say so and stop. Also ask
   whether a PMOD is connected; this version builds only hello world, so a PMOD can stay
   plugged in but is not used.
3. **Host packages.** Check each with `dpkg -s` (accept the renamed `t64` variants as
   present): `git cmake ninja-build python3 python3-venv usbutils`. Then check
   `cmake --version` is 3.27 or later (Debian 12 ships 3.25: offer `bookworm-backports` or
   Kitware's apt repository, after a yes). Install only the missing ones, with one
   `sudo apt-get install -y ...` the user has said yes to.
4. **MSDK.** Look for an install, in this order: `$MAXIM_SDK_PATH`, `~/MaximSDK`, then ask the
   user. A folder is an MSDK when it has `Libraries/`, `Tools/GNUTools/<version>/bin/arm-none-eabi-gcc`
   and `Tools/OpenOCD/openocd`. CodeFusion Studio also works: there `MAXIM_SDK_PATH` is its
   `SDK/MAX` folder and the tools are in `<cfs>/Tools` two levels up; the build finds both.
   - **None found.** Tell the user to download the MSDK **Linux** installer
     (`MaximMicrosSDK_linux.run`) from analog.com; the MSDK user guide's Installation section
     links to it (https://analogdevicesinc.github.io/msdk/USERGUIDE/#installation). The user
     runs it themselves, because it shows licenses to accept: `chmod +x MaximMicrosSDK_linux.run`
     and `./MaximMicrosSDK_linux.run` (a window; on a machine without a display,
     `./MaximMicrosSDK_linux.run in --root ~/MaximSDK` asks in the terminal). Suggest the default
     folder `~/MaximSDK`. Wait until they say it is done, then check again. Never run the
     installer for them and never accept its licenses.
   - **Check the tools run.** `<sdk>/Tools/GNUTools/*/bin/arm-none-eabi-gcc --version` and
     `<sdk>/Tools/OpenOCD/openocd --version` (it should say `Analog Devices`). If one fails with
     a missing library, `ldd` on it names the library; offer the package that provides it
     (`apt-file` or `dpkg -S`), after a yes.
   Use this folder as `MAXIM_SDK_PATH` from here on.
5. **Workspace and repos.** Ask where the workspace goes (suggest `~/capi-workspace`). In it,
   clone what is missing, on each repo's default branch, from
   `https://github.com/analogdevicesinc/`: `capi`, `capi-maxim`, `capi-hello-world`, `no-OS`.
   `no-OS` is large and not used by hello world; it holds the PMOD drivers for later. Do not
   clone `msdk` from GitHub: the installed MSDK is used. An existing checkout is used as it is:
   never pull, reset or switch the branch of one without asking. Record each repo's branch and
   short commit (`git -C <repo> rev-parse --short HEAD`) for the final report. Every build
   command exports, in the same command line:
   ```
   export CAPI_WORKSPACE=<ws> CAPI_DIR=<ws>/capi MAXIM_SDK_PATH=<sdk>
   ```
   Variables set in a shell startup file do not reach non-interactive commands, so never
   rely on them.
6. **Target.** Read `capi-maxim/boards/<board>/<board>_defconfig`: the line
   `CONFIG_MAXIM_MAX<nnnnn>=y` names the chip, and `<target>` is `max<nnnnn>` in lower case
   (e.g. `max78000`; `max32666fthr` uses `max32665`). Check that
   `capi-maxim/sdk/chips/<target>.cmake` exists, and that the OpenOCD target it names
   (`MAXIM_CHIP_OPENOCD_TARGET`) is in `<sdk>/Tools/OpenOCD/scripts/`.
7. **Build.** In `<ws>/capi-hello-world`. Do not use the presets in `CMakePresets.json`: they set
   `USE_VENDOR_TOOLCHAIN=OFF`, which skips the MSDK's compiler.
   ```
   export CAPI_WORKSPACE=<ws> CAPI_DIR=<ws>/capi MAXIM_SDK_PATH=<sdk>
   cmake -G Ninja -S . -B build-maxim/<board> -DPLATFORM=maxim -DBOARD=<board> \
     -DTARGET=<target> -DUSE_VENDOR_TOOLCHAIN=ON
   cmake --build build-maxim/<board>
   ```
   Check the configure output:
   - `Detected Maxim MCU: <target>` must name the chip from step 6.
   - `Using vendor-bundled GCC: <sdk>/Tools/...` and `Using vendor-bundled OpenOCD: <sdk>/Tools/...`
     must both appear. `Found system OpenOCD` means the MSDK's OpenOCD was not found: check
     step 4.
   - A line with `cloning` means a checkout from step 5 is missing (CAPI looks for
     `$<NAME>_DIR`, then `$CAPI_WORKSPACE/<name>`, then clones it). Fix the workspace instead of
     letting it clone.
   Read the first real error, not the last line. After an MSDK or path change, reconfigure with
   `--fresh`. Success: `build-maxim/<board>/hello_capi.elf` exists and the size table is printed.
   The `_read is not implemented` linker warnings are expected.
8. **Connect.** The board's debugger USB port must be connected (on the FTHR boards, the single
   micro-USB port; `apard32690` has no onboard debugger: it needs a MAX32625PICO or another
   CMSIS-DAP probe on P9). Check `lsusb` shows the probe (CMSIS-DAP, VID `0d28`) and find the
   console with `ls /dev/ttyACM*`. If none appears, ask the user to connect the board and wait.
9. **WSL2 and permissions.**
   - Under WSL2, tell the user to forward the probe from Windows with usbipd-win (`usbipd bind`
     and `usbipd attach --wsl` in an administrator PowerShell); that is outside this skill.
     Then repeat the checks of step 8.
   - If the user is not in `dialout` and `plugdev` (`id -nG`), or OpenOCD says
     `LIBUSB_ERROR_ACCESS`: after a yes, `sudo usermod -aG dialout,plugdev $USER`. Group
     changes need a new login (or `newgrp`); say so.
   - For the probe's udev rule, look for one in the MSDK (`find <sdk>/Tools -name '*.rules'`);
     if there is none, the rule file `60-openocd.rules` from the `contrib/` folder of ADI's
     OpenOCD fork (https://github.com/analogdevicesinc/openocd) covers CMSIS-DAP. After a yes:
     `sudo cp <rule> /etc/udev/rules.d/ && sudo udevadm control --reload && sudo udevadm trigger`.
     Under WSL2 the rule may not apply; running the flash with `sudo` is the fallback there,
     after a yes.
10. **Flash.** Flashing erases and rewrites the board's flash. Before running it, tell the user
    which board, build folder and probe it will use, show the exact command, and wait for their
    yes; never flash without it. Nothing else may hold the probe (another OpenOCD, a debugger).
    Then:
    ```
    cmake --build build-maxim/<board> --target flash
    ```
    Success ends with the image verified and the target reset (`** Verified OK **` or
    `** Programming Finished **`, then `shutdown command invoked`). `Error: unable to find a
    matching CMSIS-DAP device` means step 8 or 9 is not done.
11. **Prove it.** Read the console yourself, without a terminal program: the console is UART0 at
    115200 8N1 (UART1 on `max32660fthr`, see `capi-maxim/README.md`).
    ```
    stty -F /dev/ttyACM<n> 115200 raw -echo && timeout 5 cat /dev/ttyACM<n>
    ```
    hello world prints `Hello, World! (#<n>)` once a second; show two lines. If nothing comes,
    ask the user to press the board's reset button while you read again. `picocom -b 115200
    /dev/ttyACM<n>` (exit Ctrl-A Ctrl-X) is for the user, if installed. Only then report READY.
12. **Close.** After the contract line give: the board and chip target, the host (OS, native or
    WSL2), the MSDK path, the workspace path with each repo's branch and commit, the GCC and
    OpenOCD versions, the build folder, the flash command, the console port and one captured
    console line. Offer the `export` lines from step 5 for the user's shell startup file; do not
    write it yourself.

## Fallback

- **The MSDK installer will not start** (`Permission denied`: the execute bit, `chmod +x`;
  a Qt or `xcb` error on a machine without a display: the terminal form in step 4). If it still
  fails, show its error and point to the MSDK user guide; do not install the MSDK another way.
- **The `-D` configure fails** on a board other than `max78000fthr` or `max32655fthr`: the board
  is untested. Show the first error, the board's defconfig and chip file; ask the user before
  changing anything in capi-maxim to make it build.
- **`expected ')' before 'PRIu64'`**: the build used a distro `arm-none-eabi-gcc`, not the MSDK's.
  Check the `Using vendor-bundled GCC` line, then reconfigure with `--fresh` and
  `-DUSE_VENDOR_TOOLCHAIN=ON`.
- **OpenOCD: `Can't find target/<chip>.cfg` or unknown target**: a mainline OpenOCD was used.
  Check the `Flash targets:` line names `<sdk>/Tools/OpenOCD/openocd`, reconfigure with `--fresh`.
- **OpenOCD cannot connect** (`Error connecting DP`, `Failed to read memory`): the probe is held
  by another program, the board has no power, or the firmware on it put the core in a low-power
  mode. Ask the user to hold reset, then run the flash again while they release it. Offer the
  `erase` target only after explaining it erases the whole flash, and after a yes.
- **Flash works, console silent**: wrong port (try the other `/dev/ttyACM*`), wrong UART for the
  board (see step 11), or another program holds the port.
- **WSL2 sees no USB device**: the forwarding from Windows is not done or was lost when the board
  was replugged. Ask the user to attach it again; this skill does not set up usbipd-win.
- For anything not covered: `capi-maxim/README.md`, `capi-hello-world/README.md`, the board's
  examples in `<sdk>/Examples/<CHIP>/` and the MSDK user guide
  (https://analogdevicesinc.github.io/msdk/USERGUIDE/). Say which you used.

## Limitations

- Tested: all eight boards build on x86-64 Ubuntu with an installed MSDK (GCC 10.3, ADI OpenOCD 0.12.0); `max32655fthr` has been flashed and printed on hardware. All other boards are untested on hardware.
- Debian and Ubuntu only, x86-64. macOS, Windows-native, other distributions and arm64 hosts are not covered.
- The user downloads and installs the MSDK; the skill never fetches it or accepts its licenses.
- WSL2 USB forwarding (usbipd-win) is left to the user.
- Builds and flashes `capi-hello-world` only. PMOD applications are not covered yet; `no-OS` is cloned for them.
- Uses the latest default branch of every CAPI repo, so a later upstream change can break a step that worked before.
- Never changes boot configuration, option bytes or security settings on the chip.
