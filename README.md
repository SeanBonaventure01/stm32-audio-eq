# STM32 Audio Eq Project
Small STM32 audio eq project to further my learning of DSP. Will have an OLED screen as a UI, with some buttons and knobs to control filters.

Uses and STM32F407G Disco kit with a built in audio codec and amp

AI is being used for a lot of the setup and some of the more trivial/boilerplate things, but I will be doing all the DSP stuff myself (with the CMSIS DSP libraries).

## Building

### Prerequisites

- **Arm GNU toolchain** (`arm-none-eabi-gcc` and friends). On this machine it lives in
  `/Applications/ARM/bin` — make sure that's on your `PATH`:
  ```sh
  export PATH="/Applications/ARM/bin:$PATH"   # add to ~/.zshrc to make it permanent
  ```
- **CMake ≥ 3.22** and **Ninja** — `brew install cmake ninja`
- **stlink** for flashing — `brew install stlink` (provides `st-flash` / `st-info`).
  OpenOCD (`brew install open-ocd`) is the alternative and doubles as a debug server.
- **Submodules** (STM32Cube BSP + TinyUSB):
  ```sh
  git submodule update --init --recursive
  ```

### Configure and build

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

`CMAKE_BUILD_TYPE` selects the optimization level: `Debug` (`-Og -g3`), `Release`
(`-O2`), or `MinSizeRel` (`-Os`). The toolchain file (`cmake/arm-none-eabi.cmake`) is
wired up as the default, so no `-DCMAKE_TOOLCHAIN_FILE` is needed.

The build produces, in `build/src/`:

- `stm-audio-eq.elf` — the firmware image (also used for debugging)
- `stm-audio-eq.hex` / `stm-audio-eq.bin` — generated automatically after linking
- `stm-audio-eq.map` — link map

A flash/RAM usage summary is printed at the end of every build.

## Flashing

Connect the Disco board's **on-board ST-LINK** via the **CN1 mini-B** USB port (the one
at the ST-LINK end of the board — *not* CN5, which is the user USB). Confirm it's seen:

```sh
st-info --probe        # should report the F407 (chip id 0x413)
```

Then program it via the built-in `flash` target (rebuilds first if needed):

```sh
cmake --build build --target flash
```

### OpenOCD alternative (also the debug path)

```sh
openocd -f board/stm32f4discovery.cfg \
        -c "program build/src/stm-audio-eq.elf verify reset exit"
```

To debug, run OpenOCD as a server in one terminal:

```sh
openocd -f board/stm32f4discovery.cfg
```

and connect GDB in another:

```sh
arm-none-eabi-gdb build/src/stm-audio-eq.elf
(gdb) target remote :3333
```
