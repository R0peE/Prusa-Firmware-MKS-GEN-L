# Prusa MK2.5S firmware for FYSETC F6

This branch ports the original Prusa MK2.5S firmware to the FYSETC F6 V1.4 (ATmega2560) while keeping the upstream Prusa behaviour wherever the F6 hardware does not require a difference.

## Port changes

- Added a dedicated `MK25S-FYSETC-F6` firmware variant and F6-specific board pin definitions.
- Corrected the F6 stepper, endstop, LCD/encoder, SD, filament-sensor, heater, thermistor and fan signal mappings against the board references.
- Routed the MK52 bed heater through the F6 D8 software-PWM path because the stock Timer0 bed output is on a different MCU pin.
- Assigned the F6 timer resources explicitly and kept the hotend fan on direct GPIO to avoid timer/output conflicts.
- Configured standalone STEP/DIR/ENABLE drivers with 1/16 external STEP resolution and no UART or firmware current control.
- Disabled F6-inapplicable TMC2130, legacy SuperPINDA temperature-compensation and unsupported fan-RPM-check features.
- Kept the shared Prusa EEPROM layout and existing MKS GEN L behaviour, with a regression build for that target.
- Added a dedicated GitHub Actions workflow for the F6 English and language builds.

The detailed engineering rationale, pin references, known limitations and future-maintenance constraints are in [the F6 port engineering notes](docs/FYSETC-F6-MK25S-PORT.md).

## Build the firmware

The commands below are for Linux (Ubuntu/Debian). Run them from a terminal.

### 1. Install host tools

```bash
sudo apt update
sudo apt install -y git python3 python3-pip cmake ninja-build \
  python3-pyelftools python3-regex python3-polib
```

### 2. Get this branch

```bash
git clone --branch feature/fysetc-f6-mk25s --recurse-submodules \
  https://github.com/R0peE/Prusa-Firmware-MKS-GEN-L.git
cd Prusa-Firmware-MKS-GEN-L
```

If you already cloned the repository, switch to the feature branch and initialise/update its submodules:

```bash
git checkout feature/fysetc-f6-mk25s
git submodule update --init --recursive
```

### 3. Download the pinned firmware dependencies

```bash
./utils/bootstrap.py
```

This installs the repository's recommended CMake, Ninja, AVR-GCC and Prusa board-package versions under `.dependencies/` when they are not already present.

### 4. Configure and build the English firmware

```bash
mkdir -p build
cd build
cmake .. -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=../cmake/AvrGcc.cmake \
  -DFW_VARIANTS=MK25S-FYSETC-F6
ninja MK25S-FYSETC-F6_ENGLISH
```

The English firmware HEX is generated in the `build/` directory (named `MK25S-FYSETC-F6_FW_..._ENGLISH.hex`); the Ninja target output also includes `MK25S-FYSETC-F6_ENGLISH.hex`.

### 5. Optional: build all selected language variants

From the same `build/` directory:

```bash
ninja MK25S-FYSETC-F6-All-Languages
```

The language HEX files and release ZIP are generated under `build/` and `build/release/`.

### 6. Optional: build the MKS GEN L regression target

Run this from the repository root in a separate build directory:

```bash
mkdir -p build-mks-gen-l
cd build-mks-gen-l
cmake .. -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=../cmake/AvrGcc.cmake \
  -DFW_VARIANTS=MK25S-MKS-GEN-L
ninja MK25S-MKS-GEN-L_ENGLISH
```

This checks that shared-source changes have not broken the existing MKS GEN L target.

## Before flashing

A successful build only proves that the firmware compiles; it does not validate the assembled printer. Follow the hardware bring-up and safety checks in the [engineering notes](docs/FYSETC-F6-MK25S-PORT.md) before flashing or connecting heaters and motors. Confirm the exact HEX file and language variant before using your normal AVR flashing procedure.

## Current hardware scope and limitations

- Board: FYSETC F6 V1.4; printer: original MK2.5S; power system: user-confirmed original 12 V supply.
- Drivers: standalone STEP/DIR/ENABLE; the current accepted configuration uses 1/16 external STEP resolution.
- No UART/TMC driver communication, sensorless homing, firmware motor-current control or automatic fan-RPM checking.
- The legacy bed-temperature-based PINDA compensation is disabled; the SuperPINDA is used as a digital probe.
- Physical connector orientation, sensor polarity, heater behaviour and motion direction still require supervised hardware validation.

## A note for future contributors

Please read the [F6 port engineering notes](docs/FYSETC-F6-MK25S-PORT.md) before changing the target. Preserve upstream Prusa behaviour and make only narrowly scoped changes justified by a demonstrated F6-specific hardware or build requirement; the notes include explicit constraints for human and AI-assisted maintenance.
