# FYSETC F6 MK2.5S port — engineering notes

## Scope and non-goals

Target: Original Prusa MK2.5S mechanics and peripherals on a FYSETC F6 V1.4 (ATmega2560), with four BTT-style StepStick drivers operated only through STEP, DIR and ENABLE. The intended driver modules are interchangeable at the firmware interface: BTT TMC2209, TMC2208 or A4988 in standalone mode. No UART, SPI driver configuration, sensorless homing, StallGuard, firmware-controlled motor current, or runtime stealth/normal-mode switching is in scope.

The target should retain the Prusa MK2.5S user experience: LCD, setup wizard, self-test, SuperPINDA support, XYZ calibration, mesh bed leveling, MK52 heatbed, filament sensor and normal print operation.

## Reference baseline

- Firmware reference: official Prusa-Firmware tag `v3.14.1`.
- Existing community port: this repository's `main` branch, containing the earlier FYSETC F6 and MKS GEN L adaptations.
- Work branch: `feature/fysetc-f6-mk25s`.

The official MK25S RAMBo13a variant is the reference for printer behavior and defaults. Board-specific differences must be isolated in the FYSETC F6 board/variant definitions wherever possible.

## Initial source audit

### Confirmed from source

- The existing FYSETC F6 pin header targets ATmega2560.
- The existing X/Y/Z/E0 STEP, DIR, ENABLE and physical endstop pin assignments correspond to the ATmega2560 port mapping published in the Klipper FYSETC F6 reference configuration.
- The corrected header assigns part cooling to D44/PL5 and the hotend auto-fan to D45/PL4. The F6 hotend fan is driven as on/off GPIO because the inherited Timer4C PWM output is D8, which is the F6 bed-heater output.
- The F6 variant does not enable `FANCHECK`; tachometer pin definitions remain commented out. Consequently, this port does not provide automatic fan RPM checking.
- The F6 target retains `OLD_BED_HEATER` because the MK52 bed output requires the dedicated software-PWM path. It does not define the RAMBo motor-current PWM interface; current is adjusted on the standalone driver carriers.
- The F6 variant differs from stock MK25S RAMBo13a in Z endstop polarity and Z direction. Those differences must not be copied blindly or normalized without hardware evidence.
- FYSETC's F6 documentation distinguishes driver jumper configurations: A4988/DRV8825-class modules use the JP6 arrangement; TMC2208 standalone uses JP1 (2–3) together with JP6; TMC2130 uses a different SPI-oriented arrangement. The documentation does not explicitly list TMC2209, so do not assume the TMC2208 jumper recipe is automatically correct for every BTT TMC2209 carrier revision.

### BTT TMC2209 standalone configuration

The BTT TMC2209 V1.3 modules expose MS1 and MS2 for standalone STEP/DIR microstep selection. The TMC2209 datasheet lists the pin pair as MS2, MS1; BTT's V1.3 documentation confirms these standalone settings:

| MS2 | MS1 | STEP input resolution |
|---|---|---:|
| GND | GND | 8 |
| GND | VIO | 32 |
| VIO | GND | 64 |
| VIO | VIO | 16 |

**Important revision correction:** for the BTT TMC2209 V1.3 carrier, the standalone MS-pin choices are 1/8, 1/32, 1/64 and 1/16—not 1/2 and 1/4. The desired 1/16 external STEP resolution is selected with both MS1 and MS2 high (VIO). Internal interpolation is separate from the external STEP input resolution. The firmware's steps/mm and the F6 socket jumper routing must match the actual selected input resolution.

Do not carry over a V1.2 current formula or VREF assumption to the V1.3 carrier. Current configuration is a separate hardware task and must be based on the exact motor and V1.3 carrier specifications; no current value is assumed by this firmware port.

**User-confirmed configuration:** the installed modules are BTT TMC2209 V1.3 carriers, used in standalone STEP/DIR mode, with the user's existing F6 socket pin settings accepted as correct. The selected firmware target is 1/16 external STEP resolution. No firmware MS-pin control is used; the F6 MS1/MS2 macros remain `-1`. Further jumper or microstep-routing investigation is explicitly out of scope unless the user reports a hardware change or a concrete fault.

References: [BTT TMC2209 V1.3 documentation](https://global.bttwiki.com/TMC2209.html), [TMC2209 datasheet, revision 1.09](https://www.analog.com/media/en/technical-documentation/data-sheets/TMC2209_datasheet_rev1.09.pdf), [FYSETC F6 board documentation](https://github.com/FYSETC/FYSETC-F6).

## Independent F6 pin-map cross-check

The active firmware pin assignments were compared against Klipper's upstream `generic-fysetc-f6.cfg` and the FYSETC F6 board documentation:

- X/Y/Z/E0 STEP, DIR and ENABLE signals agree with the upstream ATmega2560 port mapping (PF0/PF1/PD7, PF6/PF7/PF2, PL6/PL1/PF4, PA4/PA6/PA2).
- X/Y/Z MIN inputs agree with PK1/PJ1/PB6.
- Hotend heater/thermistor agree with PE3/PK4; bed heater/thermistor agree with PH5/PK7.
- FAN0 part cooling is PL5/D44; FAN1 hotend cooling is PL4/D45; FAN2/control-board fan is PL3/D46. This target intentionally uses FAN0 and FAN1 only; FAN2 remains unassigned.
- The upstream board documentation describes six StepStick sockets and separate main/bed power inputs. Its published jumper recipes cover several driver families but do not explicitly document the user's BTT TMC2209 V1.3 carrier. The user has accepted the current socket/pin configuration, so this documentation gap does not trigger further investigation or firmware changes.

This cross-check validates signal-name agreement at source level. It does not prove PCB revision-specific connector routing, fitted jumper states, voltage-selector positions, or electrical behavior on the user's board.

References: [Klipper upstream FYSETC F6 pin mapping](https://github.com/Klipper3d/klipper/blob/master/config/generic-fysetc-f6.cfg), [FYSETC F6 board documentation](https://github.com/FYSETC/FYSETC-F6).

## FYSETC F6 V1.4 schematic cross-check

The vendor's V1.4 schematic (revision 1.0, dated 2020-07-28; eight sheets) was checked against the active firmware pin header and variant:

- **LCD EXP1/EXP2:** EXP1 carries BEEP, BTN_ENC, LCD_EN, LCD_RS and LCD_D4..D7; EXP2 carries BTN_EN1/BTN_EN2 plus SD SPI and card-detect signals. The schematic's net labels map to D37 (beeper), D35 (encoder click), D17 (LCD enable), D16 (LCD RS), D23/D25/D27/D29 (LCD data), D31/D33 (encoder A/B), D53/D52/D51/D50 (SD SS/SCK/MOSI/MISO), and D49 (card detect). These match the active F6 pin header. The EXP1/EXP2 connector pin assignments therefore match the firmware's logical signal map; physical cable orientation should still be checked before powering the LCD.
- **Endstops:** the schematic labels X-MIN, Y-MIN and Z-MIN on the board connectors and routes them to the MCU nets corresponding to D63/PK1, D14/PJ1 and D12/PB6 respectively. This agrees with the active firmware X/Y/Z MIN assignments. The schematic alone does not establish the correct firmware inversion for the particular mechanical switches/probe; retain the configured polarity pending a powered logic-state check.
- **Filament idler sensor:** the schematic exposes A8 on AUX-1. On the ATmega2560 this is digital D62/PK0, matching `IR_SENSOR_PIN=62`. This confirms the board-side signal route used by the firmware; it does not establish the sensor's powered output polarity or prove the harness is connected to that AUX-1 pin.
- **Fan outputs:** FAN0, FAN1 and FAN2 each use a low-side MOSFET output and a three-position supply selector: JP17, JP18 and JP15 respectively. Each selector chooses the generated +12V/5A rail or the main input rail labelled +24V. The user confirms their connected fan outputs measure the same voltage as the PSU input (12 V with the present PSU; 24 V with a 24 V PSU). Firmware uses FAN0/D44 for part cooling and FAN1/D45 for the hotend fan; FAN2/D46 remains unused. This schematic confirms the selector/output topology, while the user's measurement confirms the voltage behavior of their board.
- **Driver socket MS pins:** the V1.4 schematic shows the socket's MS1, MS2 and MS3/CS nets routed through JP6. The firmware does not drive these pins; the user has confirmed the existing configuration is correct and selected 1/16 external STEP resolution. No further jumper-level investigation is planned.

Primary source: [FYSETC official F6 V1.4 schematic PDF in the vendor repository](https://github.com/FYSETC/FYSETC-F6/blob/master/Hardware/V1.4/F6%20V1.4%20Sch.pdf). The signal assignments are independently cross-checked against both [FYSETC's own Marlin F6 1.3 (and 1.4) pin header](https://github.com/FYSETC/FYSETC-F6/blob/master/Firmware/Marlin/Marlin/src/pins/ramps/pins_FYSETC_F6_13.h) and [Klipper's generic FYSETC F6 configuration](https://github.com/Klipper3d/klipper/blob/master/config/generic-fysetc-f6.cfg). FYSETC's Marlin header explicitly lists X/Y/Z MIN as D63/D14/D12, the LCD/encoder pins and EXP1/EXP2 layout, and FAN0/FAN1/FAN2 as D44/D45/D46; these agree with this port.

## Items requiring schematic-level verification

1. Fan MOSFET outputs, connector labels and supply-selector topology are confirmed from the V1.4 schematic; the user has confirmed the connected fan voltage tracks the PSU input. Fan RPM checks remain disabled because tach input/interrupt support is not established.
2. The EXP1/EXP2 signal mapping agrees with the firmware; physical connector orientation is a hardware bring-up check.
3. Heater, thermistor and SuperPINDA mappings agree with the active F6 configuration; physical sensor readings and heater output behavior remain hardware bring-up checks.
4. The F6 does not expose the legacy RAMBo motor-current PWM interface in this configuration. Motor current remains adjusted on each standalone driver module.
5. SD-card detect/SPI and the AUX-1 A8 filament-idler signal are mapped in the V1.4 schematic and agree with the firmware. Physical cable orientation and sensor logic remain hardware bring-up checks.

## Driver model

The firmware-facing stepper abstraction is ordinary STEP/DIR/ENABLE. Driver-specific microstep selection is a hardware/jumper/carrier configuration concern and must be documented for each supported carrier. Motor current is set on the driver module using its hardware adjustment, not by firmware. No TMC-specific code should be compiled into this target unless a separate, explicitly optional feature is introduced later.

## Implementation sequence

1. Complete schematic-backed pin audit and record the F6 V1.4 connector/jumper setup.
2. Compare the legacy board support with upstream v3.14.1 and separate printer configuration from board configuration.
3. Make the target compile with generic STEP/DIR drivers and physical endstops.
4. Validate the LCD, SD, fans, thermistors, heaters, SuperPINDA and filament sensor paths.
5. Restore/verify the setup wizard, self-test and XYZ calibration on the target.
6. Add reproducible build instructions and a hardware bring-up checklist.

## Safety / validation

A successful compile is not proof of correct pin mapping. Before enabling heaters or moving motors, validate outputs with the printer unpowered where possible, then perform controlled continuity/logic checks. First powered tests must be performed with heaters disconnected or otherwise safely isolated, and heater/thermistor protection must remain enabled. Do not flash or run a build on hardware until the pin map and thermal inputs are verified.


## Additional configuration audit findings

- The F6 variant sets `TEMP_SENSOR_PINDA=0` and does not define `PINDA_THERMISTOR`, and the F6 pin map does not assign `TEMP_PINDA_PIN`. This is deliberate: Arduino A7 aliases digital D61, which is the F6 Y-direction output. The installed SuperPINDA uses the digital Z_MIN input only and has no thermistor output. The active ADC mask is therefore limited to hotend ADC12 and bed ADC15; do not re-enable a PINDA thermistor mapping on this board.
- The community language-group condition uses logical OR, which evaluates true for every motherboard. Although logical AND would exclude both MKS GEN L and FYSETC F6, that would also remove community language group 1 (including Hungarian) from these builds. The condition has therefore been left unchanged pending an explicit language/flash-size decision.
- `Firmware/config.h` has TMC2130 SPI constants defined globally. Their presence alone does not prove the TMC2130 driver code is compiled, but all build flags, includes, initialization and menu paths must be audited to ensure the FYSETC target does not select or reference the smart-driver implementation.
- README identifies the existing port as using TMC2208 drivers in standalone mode and explicitly lists fan check as disabled. The new target must not simply inherit the legacy assumptions; the user's actual carriers are BTT-style TMC2209, also used without UART.
- The existing README documents a CMake/Ninja build target named `MK25S-FYSETC-F6_ENGLISH`, which provides a useful starting point for reproducing the current community build. It is not yet evidence that this branch compiles against the official v3.14.1 baseline.


## User-confirmed hardware

- Power supply: the original MK2.5S 12 V supply has been retained (user-confirmed). The user confirms that both the F6 main input and the separate BED IN are wired to this 12 V PSU. Connector voltage and loaded output behavior still require measurement during hardware bring-up.
- Driver modules: four BIGTREETECH TMC2209 V1.3 carriers.
- Installation: FYSETC F6 V1.4 onboard driver sockets.
- Socket jumpers: user reports the existing/default jumpers are still installed; no jumper changes have been made.
- Driver connection: STEP/DIR/ENABLE only; no UART wiring or firmware driver communication.

**User-confirmed:** the existing F6 socket/pin configuration is accepted as correct. No further microstep jumper investigation is required for this port.


## Working microstep target (user decision)
- Use **1/16 external STEP input microsteps** as the user-confirmed firmware target for all four BTT TMC2209 V1.3 carriers.
- For the BTT TMC2209 V1.3 standalone table above, this corresponds to MS2=VIO and MS1=VIO.
- Treat the existing hardware pin configuration as settled per the user's confirmation. No additional JP6 or MS1/MS2 investigation is planned.
- Configure the firmware's steps/mm and any driver-specific step pulse assumptions consistently for 1/16 input microsteps. Do not confuse the carrier's internal interpolation with the external STEP input resolution.
- Keep the generic STEP/DIR/ENABLE implementation; do not add UART or runtime microstep switching.
- Revisit this decision only if the physical socket routing or a later driver choice requires a different external STEP resolution.


## Initial implementation changes

- FYSETC F6 MS1/MS2 pin macros for X, Y, Z and E0 are now set to `-1`. This prevents the inherited generic microstep setup path and M350/M351 handlers from driving MCU pins for driver microstep selection. Microstep resolution is a fixed hardware configuration selected at the driver sockets/carriers; the firmware does not dynamically switch it.
- The MK25S-FYSETC-F6 default axis steps are written explicitly as `{100, 100, 400, 133}`. The Z value is numerically identical to the previous `3200/8`; this makes the intended 1/16 external STEP configuration easier to audit.
- Reviewed the community language group condition and deliberately left it unchanged: switching to logical AND would remove group 1 languages (including Hungarian) from this target. Decide the intended language set and flash budget before revisiting it.
- No TMC2130 support is enabled by the FYSETC variant. TMC2130 source files remain in the common source list, but their driver-specific code is guarded by `#ifdef TMC2130`; continue auditing the compile definitions and runtime menu paths before treating the driver integration as complete.
- The repository's original GitHub Actions workflow does not trigger on pushes to this feature branch (its push filter is limited to `MK3` / `MK3_*` branches and version tags). A focused `.github/workflows/fysetc-f6-build.yml` workflow has now been added for this branch; it configures only `MK25S-FYSETC-F6` and builds the English image. The focused workflow now builds the English image and all selected language variants; the latest successful run is recorded in the CI section at the end of this document.


## Board pin-map corrections (FYSETC F6 V1.4)

Cross-checked the legacy pin header against the FYSETC F6 pinout and the Klipper generic F6 mapping:

- Part-cooling fan output is Arduino D44 / PL5 (FAN0). The variant's hotend fan is Arduino D45 / PL4 (FAN1). The old Prusa port had these reversed; `FAN_PIN` is now 44 and `EXTRUDER_0_AUTO_FAN_PIN` is now 45.
- The F6 LCD encoder mapping is `BTN_EN1=31`, `BTN_EN2=33`, `BTN_ENC=35`. The legacy header had EN1 and EN2 swapped; corrected.
- The filament idler sensor is connected to PK0, Arduino digital pin 62 (A8). The legacy header incorrectly set `IR_SENSOR_PIN=15`; corrected to 62.
- Main step/dir/enable and endstop mappings align with the generic F6 mapping: X PF0/PF1/PD7, Y PF6/PF7/PF2, Z PL6/PL1/PF4, E0 PA4/PA6/PA2; X-min PK1, Y-min PJ1, Z-min PB6.
- F6 does not provide the legacy RAMBo digital-pot or PWM motor-current interface in this configuration. Removed inherited RAMBo current-setting macros from this variant. Current remains a driver-carrier hardware adjustment; no firmware current control is exposed.

Sources used for pin cross-check:
- FYSETC F6 repository / V1.4 hardware files: https://github.com/FYSETC/FYSETC-F6/tree/master/Hardware/V1.4
- Klipper generic F6 mapping (ATmega2560 port/pin and fan connector mapping): https://github.com/Klipper3d/klipper/blob/master/config/generic-fysetc-f6.cfg
- FYSETC F6 board overview and pin definitions: https://github.com/FYSETC/FYSETC-F6

These changes are source-reviewed only; verify fan connector labels and the idler sensor connector physically before operating the printer.


## Driver-mode and self-test implementation

- The FYSETC variant now rejects `TMC2130` at compile time. This target is explicitly a standalone STEP/DIR/ENABLE build and must not silently compile the Einsy/TMC2130 smart-driver path.
- The generic MS1/MS2 helper implementations are now compiled only when real MS1 GPIO pins are present. With the F6 socket jumpers selecting the resolution, the firmware no longer builds unused GPIO read/write helpers for `-1` pins.
- The pulley self-test still performs its motion/endstop checks, but the temporary current-boost/restore operations are compiled only for boards that actually define the motor-current PWM output. The F6 version therefore tests the mechanical path at the carrier's fixed hardware current.
- The first CI build failed because `microstep_readings()` attempted to use `READ(-1)` after the F6 MS pins were disabled. This was corrected by guarding the complete microstep GPIO helper set. Later CI runs are being used to validate the correction.


## ADC build failure and correction

- CI exposed that the ADC configuration conditional had the same logical-OR bug previously identified in the community-language conditional. The OR expression was true for all boards, so the F6-specific two-channel mask (ADC12 hotend, ADC15 bed) was never selected. The ADC initializer then failed its compile-time assertion because it starts at channel 12 but the generic mask did not include channel 12.
- Corrected only the ADC selection condition to logical AND. The separate community-language conditional remains unchanged pending the language/flash decision.
- Expected F6 ADC configuration is exactly two channels: ADC12 / A12 for the hotend thermistor and ADC15 / A15 for the bed thermistor. No PINDA thermistor channel is mapped; A7/D61 is reserved for Y_DIR.


## First successful build

- GitHub Actions run 16 completed successfully for commit `f085b7e8` (focused English target).
- AVR memory report: program 193,766 bytes (73.9% of flash); data 5,317 bytes (64.9% of SRAM). This is the English firmware target only.
- The focused workflow now uploads `build/*.hex` as the `MK25S-FYSETC-F6-ENGLISH` artifact after a successful build.
- The successful build confirms compile/link only. It does not validate the board wiring, motor directions, thermistor curves, heater outputs, fan connector orientation, display behavior or calibration mechanics.


## Arduino core pin-numbering cross-check

- Compared the FYSETC F6 `pins_arduino.h` with the exact `prusa_einsy_rambo` variant pin map supplied by the `prusa3dboards-1.0.6` core used by CI. The relevant digital pin-to-port mappings match, including D31=PC6, D33=PC4, D44=PL5, D45=PL4 and D62=PK0.
- This confirms that the firmware's Arduino digital pin numbers resolve to the expected ATmega2560 ports under the current Prusa core; the build is not accidentally using a conflicting pin-numbering scheme.


## Bed-heater PWM trace

- Kept `OLD_BED_HEATER` for the F6 variant. In the current firmware, the only `HEATER_BED_PIN` write path in `temperature.cpp`'s normal software-PWM loop is guarded by this macro. Removing it would leave the MK52 bed output without its PWM switching path. The variant now documents this dependency inline.
- The F6 bed output remains mapped to D8 / PH5 and the bed thermistor to ADC15 / A15. This is a firmware-path audit, not a loaded-heater test; do not energize the bed until thermistor readings and heater switching have been verified on the assembled printer.


## Multilingual build verification

- GitHub Actions run 20 completed successfully for commit `55efad0d`: both the English firmware target and `MK25S-FYSETC-F6-All-Languages` built successfully.
- The all-languages target includes the configured main and community language catalogs, including Hungarian (HU). It also produces the release ZIP containing the generated language HEX files.
- The workflow uploads the generated `build/*.hex` files and `build/release/*.zip` together. The artifact label has been updated to `MK25S-FYSETC-F6-FIRMWARE` to reflect that it contains the language builds as well as English.
- Successful multilingual build is still compile/package verification only; it does not establish hardware safety or functional calibration.


## Heater and thermistor configuration cross-check

- The F6 variant retains the stock MK25S thermistor selections: hotend `TEMP_SENSOR_0=5`, bed `TEMP_SENSOR_BED=1`; these match the repository's `MK25S-RAMBo13a` reference variant.
- The configured safety limits also match the MK25S reference: hotend maximum 305°C for the standard thermistor configuration and bed maximum 125°C.
- The F6-specific analog routing is hotend ADC12 / A12 and bed ADC15 / A15. This agrees with the F6 pin map and the ADC mask fixed above.
- These are configuration-level comparisons only. Validate displayed room-temperature readings against an independent thermometer before enabling either heater, then test each heater separately under supervision.


## Published CI artifact

- GitHub Actions run 25 passed for commit `22646df4`, including English and all selected language variants.
- Artifact: `MK25S-FYSETC-F6-FIRMWARE` (8,460,350 bytes), containing the generated HEX files and multilingual release ZIP.
- Artifact SHA-256: `562d1b47c1a27926ab6921774ed7fe2afe3fc504ae5d60268d2c59f15eb8ac1c`.
- Artifact is available from the Actions run page: https://github.com/R0peE/Prusa-Firmware-MKS-GEN-L/actions/runs/52875129732

## Homing, endstop and XYZ-calibration audit

Source-reviewed on the feature branch; no hardware motion has been performed.

### Normal homing

- The shared configuration sets all three axes to home toward MIN (X_HOME_DIR, Y_HOME_DIR and Z_HOME_DIR are all -1).
- Non-TMC X/Y homing uses the physical MIN inputs. It performs an initial move away from the stop, a long endstop-seeking move, then a repeatable bump move. The default bump count is one. The final coordinate offset is the existing Prusa 0.64 mm non-TMC backoff.
- Z homing moves toward the bed, retracts by the configured homing retract distance, then makes a slower second approach. It uses the Z_MIN input, which is also the SuperPINDA signal on this target.
- With mesh bed leveling enabled, G28 raises Z, homes X/Y, moves to the configured first mesh reference point, and then homes Z. This preserves the Prusa safe-probe sequence.
- No TMC2130 DIAG, StallGuard, UART or SPI signal is used by these paths in this target.

### Endstop polarity and Z-specific differences

- Global ENDSTOPPULLUPS is enabled. The F6 variant selects X/Y inversion 0 and Z inversion 1.
- The Z input polarity is shared by normal stepper endstop sampling, the LCD endstop diagnostic/self-test, and the direct XYZ calibration probe callback. In xyzcal.cpp, _PINDA is derived from READ(Z_MIN_PIN) != Z_MIN_ENDSTOP_INVERTING; therefore a wrong Z inversion would break both Z homing and SuperPINDA-based XYZ calibration.
- Compared with the stock MK25S-RAMBo13a reference, the F6 target intentionally differs in both Z_MIN_ENDSTOP_INVERTING (1 rather than 0) and INVERT_Z_DIR (1 rather than 0). These values are not to be normalized to the RAMBo defaults: they are board/wiring-specific and must be confirmed on the assembled F6 printer.
- Expected logic with the current configuration: X/Y normally-closed switches should report open when idle and triggered when actuated; the SuperPINDA should report open away from the bed and triggered when brought close to the steel sheet. Confirm this with M119 before any homing or calibration motion.

### Direct-step XYZ calibration

- NEW_XYZCAL uses sm4.cpp to generate its own step pulses while the normal stepper interrupt is disabled. This is separate from the ordinary planner/stepper movement path.
- The F6-specific direct-step port mapping in sm4.cpp matches the F6 header: X/Y/Z direction on PF1/PF7/PL1 and step on PF0/PF6/PL6. The code applies the same INVERT_X_DIR, INVERT_Y_DIR, INVERT_Z_DIR and INVERT_E0_DIR values when setting direction bits, so the F6 Z direction inversion is honored by both normal motion and XYZ calibration.
- The calibration search uses the Z_MIN/SuperPINDA input as its stop callback. No separate probe pin or TMC diagnostic input is assumed.

### Self-test behavior
- In the non-TMC build, the LCD self-test checks X, Y and Z by moving the relevant axis in small increments toward MIN and polling all three MIN input states. It distinguishes a missing expected endstop from an unexpected other-axis trigger.
- The self-test's Z phase starts from the bed reference location, raises Z for clearance, and then performs its Z-axis check. The same Z polarity macro is used by the self-test and the calibration code.

### Hardware bring-up gate

Before running G28, the self-test, or XYZ calibration:

1. With motors disabled and heaters off, issue M119. Confirm X/Y report open and Z reports open with the probe away from the steel sheet.
2. Manually actuate each X/Y switch and bring the SuperPINDA close to a steel target. Confirm only the corresponding input changes to triggered. Release/move away and confirm it returns to open.
3. With the toolhead clear of the bed and the printer mechanically supported as appropriate, test each motor direction using a very short, slow jog: positive X right, positive Y toward the rear, positive Z away from the bed. Stop immediately if any axis moves the opposite way.
4. Only after those checks pass, perform controlled homing with a hand on power and clear access to stop motion. Then verify probe repeatability before running XYZ calibration.

These are required physical checks, not compile-time assertions. The current successful CI build does not prove endstop polarity, motor direction, probe behavior or calibration repeatability.

## Setup wizard, SuperPINDA option and mesh-leveling audit

Source review only. The wizard and calibration functions are shared Prusa firmware paths; no wizard has been run on F6 hardware.

### Wizard sequence and prerequisites

- On a fresh setup, the wizard runs Self-test, XYZ calibration (M45 with onlyZ=false), Z calibration (M45 with onlyZ=true), then filament/load and first-layer calibration. The Restore state resumes at the first incomplete calibration status stored in EEPROM.
- The F6 target does not define TMC2130, so both M45 calibration stages take the non-TMC path: manual Z carriage alignment rather than TMC2130 automatic Z alignment. This is expected for standalone STEP/DIR drivers.
- XYZ and Z calibration clear the known-position flags and reset mesh/skew transforms before beginning. The sequence then homes XY and uses the Z_MIN/SuperPINDA input for the bed reference and calibration measurements.
- The setup wizard's filament sensor stage is compiled for FSENSOR_IR, matching the MK25S reference variant. The F6 header maps the sensor signal to D62/PK0; the sensor's physical connector and active logic still need confirmation.

### Mesh bed leveling

- The F6 target retains the stock MK25S 7x7 mesh, probe offsets (+23 mm X, +5 mm Y), 5 mm Z search height, and 0.2 mm calibration height.
- G80 uses the Z_MIN/SuperPINDA signal for each probe measurement. Where valid Z-calibration data exists in EEPROM, the firmware reconstructs the base 3x3 reference mesh and probes the remaining points; otherwise it probes the full mesh and uses the broader initial search threshold.
- The mesh routine uses the shared endstop API and has no mandatory TMC2130 dependency. TMC2130-specific crash/driver sections are conditional and are not compiled for this target.
- A failed mesh measurement can enter the non-TMC manual Z-alignment recovery path, then re-home and retry. This is why the Z direction, Z polarity and mechanical top alignment must all be checked before first G80.

### SuperPINDA temperature-compensation settings

- The F6 variant defines SUPERPINDA_SUPPORT but does not define PINDA_THERMISTOR or PINDA_TEMP_COMP. The ADC mask therefore remains limited to hotend ADC12 and bed ADC15; no probe thermistor is sampled, and the unsupported SuperPINDA temperature-compensation override is not exposed in the LCD menu.
- The EEPROM_PINDA_TEMP_COMPENSATION field remains allocated for shared EEPROM-layout compatibility, but the F6 target does not use it as a runtime override.
- F6 defines DISABLE_PINDA_TEMP_COMPENSATION. This excludes the legacy thermistor-less G80 preheat/retry sequence and post-mesh application of bed-temperature-based PINDA Z offsets. It also removes the G75/G76 temperature-interpolation/calibration G-code cases and their LCD helper entry points from the F6 build. The M861 table-management command is already compiled only for PINDA_THERMISTOR builds, which F6 does not enable.
- Existing EEPROM_TEMP_CAL_ACTIVE and EEPROM_PROBE_TEMP_SHIFT fields remain allocated and initialized for shared EEPROM-layout compatibility, but the F6 runtime does not read or apply their legacy bed-temperature compensation values. The SuperPINDA has internal temperature compensation and no thermistor output.

### Current conclusions

- No TMC2130-only prerequisite was found in the wizard's standard self-test -> XYZ -> Z -> first-layer flow. The non-TMC branches are present and are selected by the target's compile configuration.
- The 7x7 mesh, probe offsets and core calibration dimensions match the stock MK25S RAMBo13a variant.
- Remaining high-risk checks are physical: verify all MIN/probe signal states, top Z alignment, positive motor directions, SuperPINDA trigger repeatability, and filament sensor behavior before allowing the wizard to proceed beyond self-test.




## IR filament sensor, LCD and SD interface audit

### Digital IR filament sensor

- The selected configuration is FILAMENT_SENSOR_TYPE=FSENSOR_IR, not FSENSOR_IR_ANALOG. The runtime implementation configures IR_SENSOR_PIN as an input with its internal pull-up enabled and treats a low input as filament present. The F6 mapping is D62/PK0/A8.
- The analogue variant's voltage sampling, voltage fault checks and sensor-revision detection are not compiled for this target. The ADC mask correctly does not reserve A8 for this digital sensor.
- The normal firmware loop calls fsensor.update(); when enabled and ready, it polls the digital input and generates insertion/removal events. EEPROM settings control whether the sensor is enabled, autoload is enabled and runout handling is enabled. The physical sensor connector, supply voltage, signal polarity and actual idler response remain unverified on the F6 hardware.
- The inherited LCD self-test only enters the IR sensor/MMU sequence when MMU2::mmu2.Enabled() is true. That sequence asks for a filament slot and runs MMU tool-change/unload operations; it is not an independent electrical test of D62. With MMU2 disabled (the firmware's default EEPROM setting), the IR self-test stage is skipped. Do not interpret a successful non-MMU self-test as validation of the filament sensor. Verify insertion/removal and runout behavior separately after the printer is mechanically safe.

### LCD and encoder

- The target uses the standard 20x4 RepRapDiscount Smart Controller software interface. The configured 4-bit LCD signals are RS D16, Enable D17, and data D23/D25/D27/D29; the beeper is D37.
- Encoder A/B are D31/D33, click is D35, and the kill input is D41. ultralcd_init() configures the encoder and click pins as inputs with pull-ups. The LCD driver configures the RS/Enable/data pins as outputs and drives the display in 4-bit mode.
- These are the F6 pin-header assignments in the board pin map. The exact physical cable/header orientation and the display's compatibility with the F6 connector must still be confirmed before powering the display from the board.

### SD card interface

- SDSUPPORT is enabled. The target maps SD chip-select to D53 and card-detect to D49. On the ATmega2560 hardware-SPI interface, the corresponding SPI pins are D50/MISO, D51/MOSI and D52/SCK; D53 is also the hardware SS pin and is used as the SD chip-select.
- The shared card-detect logic treats the input as active-low because SDCARDDETECTINVERTED is explicitly undefined in Configuration_adv.h. ultralcd_init() enables the D49 input pull-up and samples the initial card state.
- Firmware pin definitions and generic SD code are internally consistent, but the F6 SD socket's card-detect switch polarity, SPI routing and any onboard level/power circuitry have not been electrically verified. Confirm card insertion/removal status and read a known-good card before relying on SD printing.

### Remaining physical validation

- Confirm the IR sensor's D62 signal changes state with the idler/filament and that the configured active-low logic matches the actual sensor board.
- Confirm the LCD displays correctly, the encoder rotates in the expected direction, click works, and the kill input is not held active.
- Confirm D49 changes state on card insertion/removal and that SD initialization can read a known-good card. These tests are separate from CI compilation.


## Startup, power control and recovery audit

### PSU control and power-hold signals

- The F6 pin map sets PS_ON_PIN=-1 and SUICIDE_PIN=-1. setup_powerhold() therefore does not attempt to switch or latch the PSU. This is intentional for a board/printer powered by its normal external supply path; the firmware cannot turn the PSU off or on through these signals.
- POWER_SUPPLY remains the generic ATX setting in Configuration.h, but with PS_ON_PIN absent it has no physical control effect on this target. Do not infer PSU switching support from POWER_SUPPLY=1.
- The target does not define UVLO_SUPPORT. power_panic.cpp compiles its power-loss interrupt and recovery implementation only under UVLO_SUPPORT; consequently the F6 target has no firmware power-panic interrupt/recovery. The inherited implementation assumes TMC2130 microstep-counter/current operations in its UVLO motion path and must not be enabled for standalone STEP/DIR drivers without a dedicated redesign. Normal power loss can therefore interrupt a print without resumable power-panic recovery.
- VOLT_PWR_PIN and VOLT_BED_PIN are not enabled in the F6 pin map; the commented pin suggestions are not active voltage-monitor inputs.

### Watchdog and startup ordering

- The F6 variant enables WATCHDOG and the board pin header sets WATCHDOG_SOFT_RESET_VALUE to WDTO_2S, allowing the bootloader time to finish before the application watchdog timeout is applied.
- setup() initializes the LCD and serial path, then calls fsensor.init() before the later eeprom_init(). This ordering is inherited from the common firmware. For a blank EEPROM, the sensor's enable/autoload/runout bytes are erased (0xFF), which is intentionally truthy and corresponds to the documented enabled defaults; the action byte's 0xFF sentinel is normalized to Continue. eeprom_init() does not overwrite these settings. Existing stored 0/1 settings are read directly. No ordering change is warranted from this review.
- MMU2 is separately initialized with a default of disabled, so the filament sensor can operate in standalone mode without starting MMU serial communication.

### Cooling and driver-current implications

- The F6 target has no configured controller-fan output (CONTROLLERFAN_PIN is -1). FAN0/D44 is the part-cooling output and FAN1/D45 is assigned to the hotend's automatic cooling fan; FAN2/D46 is currently unused.
- The F6 V1.4 schematic gives each fan output its own supply selector: JP17 for FAN0/D44, JP18 for FAN1/D45 and JP15 for FAN2/D46. Each selects between the +12V/5A rail and the board's main input rail (labelled +24V in the schematic). The user has confirmed that the original 12 V MK2.5S supply is retained, so the main-input rail is 12 V in this build despite the schematic net label. The +12V/5A option is also nominally 12 V. Before connecting the stock fans, verify the selector position on the actual board and measure the voltage at each fan header; do not rely on the schematic net label alone.
- BTT specifies active cooling for the TMC2209 V1.3 carrier above 1.2 A. Z_AXIS_ALWAYS_ON is enabled, so the Z drivers are deliberately kept enabled. The firmware does not control standalone driver current and cannot reduce it during idle or power-panic handling. Carrier heatsinks and adequate airflow must therefore be provided and verified against the actual motor current. If a dedicated driver fan is required, FAN2 is available but is not configured by this port; do not repurpose the part-cooling or hotend fan outputs.

### Current conclusions

- PSU switching and power-panic recovery are not features of this F6 port. These absences are explicit and preferable to accidentally invoking RAMBo/Einsy or TMC2130-specific behavior.
- The watchdog path is configured for the board's bootloader timeout. The pre-eeprom_init filament-sensor initialization is compatible with the EEPROM erased-value defaults and is not presently a defect.
- Before sustained motion/printing, verify physical driver heatsinks and cooling, hotend fan operation on D45, part-cooling fan operation on D44, and the actual external PSU power behavior.


## Heater protection and temperature-control audit

- The F6 target retains the stock MK25S thermistor selections: hotend sensor type 5 on ADC12/A12 and bed sensor type 1 on ADC15/A15. The default limits are hotend 30-305 °C and bed 30-125 °C. These are configuration-level selections; actual displayed room-temperature values and response to sensor disconnection must be verified on the assembled printer before enabling either heater.
- PID control is enabled for both hotend and bed. The target uses the stock MK25S PID constants for the standard thermistor configuration. The bed's output switching uses the explicit OLD_BED_HEATER software-PWM path already documented above.
- Although the generic Marlin THERMAL_RUNAWAY_PROTECTION_* options are commented out in Configuration.h, this firmware has its own temperature-runaway implementation. The MK25S variant defines TEMP_RUNAWAY_EXTRUDER_HYSTERESIS/TIMEOUT and TEMP_RUNAWAY_BED_HYSTERESIS/TIMEOUT; temperature.cpp calls the checks from the temperature-management ISR. The configured timeouts are 45 seconds for the hotend and 360 seconds for the bed, with the variant's corresponding hysteresis thresholds. Do not mistake the commented generic Marlin options for a complete absence of runaway monitoring.
- Raw min/max thermistor checks are also active through HEATER_0_MINTEMP/MAXTEMP and BED_MINTEMP/MAXTEMP. A thermistor disconnect, short or out-of-range reading is handled through the firmware's temperature error path, which disables heater output and requires user intervention/restart as appropriate.
- The thermal model feature is not enabled by this target. The F6 port relies on the existing MK25S PID, raw min/max checks and Prusa temperature-runaway monitor; no additional protection behavior is claimed.
- First hardware heater validation must be conservative: verify both cold readings against an independent thermometer, confirm the hotend and bed readings respond plausibly as they warm, test each heater separately with the printer attended, and confirm the hotend fan on D45 starts automatically above its configured threshold. Never perform an unattended initial heat test.


## Timer4 hotend-fan routing correction

- A runtime audit found that the inherited tone04.c timer4_set_fan0() did not actually use EXTRUDER_0_AUTO_FAN_PIN as a hardware-routing selector. Its PWM implementation always enabled Timer4 channel C (OC4C), which is ATmega2560 Arduino D8. On the FYSETC F6, D8 is HEATER_BED_PIN, while the hotend fan is physically mapped to D45/PL4. The original MK25S/RAMBo mapping used D8 for the hotend fan, so this hidden assumption was valid there but not on F6.
- The F6 variant now defines EXTRUDER_AUTO_FAN_USE_GPIO. Under this target-specific option, timer4_set_fan0() drives the configured D45 GPIO directly as on/off and does not enable OC4C or scale OCR4C during tone generation. The generic Timer4C PWM path remains unchanged for existing boards.
- This binary fan mode is sufficient for the F6 configuration: EXTRUDER_AUTO_FAN_SPEED is 255, the automatic control switches the fan fully on above 50 degrees C (and on when a temperature error forces cooling), and no EXTRUDER_ALTFAN_DETECT mode is enabled. A compile-time guard rejects enabling that unsupported alternate-fan mode on this target.- Timer4 remains the beeper/tone timer. Its OC4C output is left disconnected, so it no longer competes with the D8 bed-heater software-PWM output. The hotend fan is switched on D45 directly. D44 remains the part-cooling fan output.
- CI verification after this source correction: GitHub Actions run 35, 52878902591, completed successfully. Both the English build and all selected language variants passed, and the MK25S-FYSETC-F6-FIRMWARE artifact was uploaded (artifact ID 18294496982, SHA-256 45f423de64f93d31574acf21d3d88e9c226665f61414aa2faff9054fd218c670). This confirms compilation only; fan/bed electrical behavior still requires bench validation.


## Timer and shared-peripheral audit follow-up

- The normal stepper pulse scheduler uses Timer 1 compare-A. Timer 2 remains the system clock/software-PWM timer. The temperature manager uses the board-selected Timer 5 compare-A in CTC mode. Timer 4 remains the tone/beeper timer.
- The F6 hotend fan uses D45/PL4 as direct GPIO, and the part-cooling fan uses D44/PL5 through the existing software-PWM path. Both pins are also ATmega2560 Timer 5 output-compare pins (OC5B and OC5C respectively). The firmware must keep those hardware compare outputs disconnected while using the pins as GPIO.
- The temperature timer already disconnects Timer 5 compare channels A and B. The F6 board header now defines TEMP_TIM_DISABLE_COMC, and temperature.cpp conditionally disconnects channel C as well. This is target-specific so boards that use their timer's channel C for another purpose retain their existing behavior.
- The legacy Timer 5 prescaler change in st_current_init() is guarded by MOTOR_CURRENT_PWM_XY_PIN. The F6 variant no longer defines that interface, so the legacy current-control path does not alter Timer 5 configuration on this target.
- Timer 4's OC4C/D8 bed-heater conflict is handled separately by EXTRUDER_AUTO_FAN_USE_GPIO, documented above. Timer 4 remains available for beeper timing without driving the bed output.
- This is a source-level resource audit, not a scope/logic-analyzer measurement. Verify D44 fan switching, D45 hotend-fan switching, D8 bed PWM and beeper operation independently on the assembled board.

### SD, SPI and kill-input startup paths

- Sd2Card::init() configures the ATmega2560 hardware SPI pins (D50/MISO, D51/MOSI, D52/SCK) and D53 chip select directly through the SdFat SPI implementation. The setup() call to the separate shared spi_init() is intentionally skipped for both MKS GEN L and F6; the SD initialization path does not rely on that call.
- D53 is also the ATmega2560 hardware SS pin and is explicitly configured as an output by the SD driver, as required for master SPI mode. D49 card detect is configured as an input with pull-up by ultralcd_init(); current shared logic treats insertion as active-low because SDCARDDETECTINVERTED is undefined.
- setup_killpin() is called from setup() and configures D41 as input with pull-up. The main inactivity loop polls it and invokes the kill path after a sustained active-low reading; it is not an interrupt-driven emergency stop.
- The code paths are internally consistent. Actual F6 socket routing, card-detect switch polarity, LCD kill-button wiring and SD power/level circuitry remain hardware checks.


## Latest CI verification

- GitHub Actions workflow run 47: https://github.com/R0peE/Prusa-Firmware-MKS-GEN-L/actions/runs/52881708775
- Result: success. The English firmware build, all selected language variants and firmware HEX artifact upload completed successfully.
- Built source commit: `340e74fec5b04b594aa5f274cabdcccc3cf40295`.
- Artifact: `MK25S-FYSETC-F6-FIRMWARE` (ID `18294833241`), SHA-256 `9878463c7cb100889ee1e8ebad28557e27c7b319a76280c3be93c83ae9a43eee`; expiry 2027-03-31.
- CI verifies compilation and artifact creation only. It does not validate physical pin routing, jumper states, motor directions, thermistor accuracy, fan/bed electrical interaction, LCD/SD wiring or calibration behavior.

## Analog/digital pin-alias check

- A numeric overlap in the board header (`Z_MIN_PIN=12` and `TEMP_0_PIN=12`) is not a physical collision: `Z_MIN_PIN` is digital D12, while `TEMP_0_PIN` is ADC channel A12 (digital pin D66 on the ATmega2560).
- A more important latent conflict exists for the unused probe thermistor input: `TEMP_PINDA_PIN=7` means ADC channel A7, which is also digital D61/PF7. The F6 assigns D61 to `Y_DIR_PIN`. The current build does not define `PINDA_THERMISTOR`, does not sample ADC7, and uses the digital SuperPINDA input on D12 instead; therefore there is no active conflict. Do not enable `PINDA_THERMISTOR` on this pin map without relocating the thermistor input and re-auditing the ADC/GPIO routing.
- The source-level numeric pin scan found no other duplicate active digital GPIO assignments in the F6 board header. This does not replace checking the F6 V1.4 schematic and connectors.


## Runtime audit: EEPROM migration and first boot

- The M500 settings record remains the existing Prusa `EEPROM_VERSION "V2"` layout. Its `M500_conf` structure is guarded by a 209-byte compile-time size assertion. The F6 port has not changed this structure or its version, so there is no new record-layout migration required by the current source changes.
- The record still contains the legacy `axis_ustep_resolution[4]` field. In the non-TMC build it is initialized to 16 in the hardcoded defaults, but it is not applied to hardware: the F6's physical socket jumpers select microstepping. M350's TMC path is excluded; M351's GPIO path is compiled only when real MS1 pins exist, and all F6 MS pins are -1.
- `check_printer_version()` records both printer type and motherboard type. A printer-type change resets M500 motion/configuration settings to firmware defaults. A motherboard-only change displays the board-change confirmation and updates the board ID, but deliberately preserves the existing M500 settings. This is suitable for the same MK2.5S mechanics, but means any previously saved M92 values survive a RAMBo-to-F6 change. Before the first motor movement, inspect M503 and confirm X/Y/Z/E steps/mm match the F6's 1/16 external-step configuration (100/100/400/133) and the actual extruder mechanics. Do not assume a board-change prompt automatically resets these values.
- First-boot defaults initialize the wizard-active flag to 1, MMU enabled to 0, and silent-mode EEPROM byte to the legacy default. Filament-sensor erased EEPROM values are handled as enabled defaults by the existing firmware. The F6 does not use the TMC2130 crash-detection, driver-current or variable-microstep initialization blocks.
- M502 restores the compiled M500 configuration in RAM; M500 persists it. It does not erase the independent sheet, mesh, calibration, filament-sensor, or printer-statistics EEPROM areas. No automatic EEPROM erase or destructive migration was added.

## Runtime audit: heater shutdown and fault handling

- Raw thermistor min/max checks and the Prusa temperature-manager fault state machine remain active for both heaters. The F6 variant retains MK25S thermistor types and temperature limits, PID control, and the custom preheat/runaway timeout checks. The hotend and bed outputs are the F6-specific pins already documented (D5 and D8).
- `set_temp_error()` immediately calls `disable_heater()` and forces the hotend fan on. The temperature manager refuses to accept new target temperatures while the error state remains active. The foreground handler reports the appropriate hotend/bed MIN, MAX, preheat or runaway error.
- For this F6 build, thermal-model recovery is not compiled. Ordinary min/max and runaway failures take the hard-stop path; the firmware does not automatically resume a print after these faults. The LCD resume path separately refuses to continue while `get_temp_error()` is set. A min-temperature condition that clears still requires a printer restart, as the source explicitly chooses that safer behavior.
- `disable_heater()` sets both targets to zero, propagates the new targets to the temperature manager, and runs the PID update inside an atomic section. The F6 uses the restored `OLD_BED_HEATER` GPIO/software-PWM path; the user confirmed this legacy configuration/code was needed because bed heating did not work without it in their earlier port. Keep this path enabled: it is not interchangeable with the newer dedicated bed-PWM timer implementation without revalidating the F6 output routing.
- Hardened the `OLD_BED_HEATER` shutdown path: within the same atomic section, `disable_heater()` now explicitly zeros `soft_pwm_bed` and drives `HEATER_BED_PIN` LOW immediately. `soft_pwm_core()` has a local cached duty, but it only refreshes that cache at `pwm_count == 0`; during the remainder of the current cycle it can only retain or further lower the output, and at the next cycle boundary it reads the published zero duty. Thus the stale cached value cannot turn the bed output back on after the immediate LOW write. This is a source-level timing/control-flow argument, not a substitute for scope/bench validation of the physical D8/MOSFET path.
- The F6 `OLD_BED_HEATER` path also honors the shared `bedPWMDisabled` flag in `soft_pwm_core()`, holding the physical D8 output during the MBL/PINDA measurement window. The flag is volatile because the foreground calibration code writes it while the Timer2 software-PWM interrupt reads it. Heater shutdown remains separate: `disable_heater()` zeros the requested duty and drives D8 LOW immediately.
- The safety timer and M112/kill paths also request heater shutdown. F6 cannot physically remove PSU power through firmware because PS_ON and SUICIDE are not assigned. Heater output shutdown is therefore distinct from disconnecting mains/DC power.

## Runtime audit: LCD menus and hardware-specific G-code

- TMC2130-only LCD features (crash detection, belt status, driver linearity correction and TMC homing calibration) are compiled out for F6. The non-TMC manual Z calibration and physical endstop diagnostic paths are selected instead.
- M350's TMC variable-resolution path is excluded. M351's MS-pin toggling code is compiled only when X_MS1_PIN is a real GPIO; F6 sets all driver MS pins to -1, so it performs no pin writes. This is intentional because the F6 socket jumpers set 1/16 microstepping.
- M907 only changes current when a digipot or motor-current PWM interface exists. Neither is assigned on F6. M908 is similarly inactive without DIGIPOTSS_PIN. M910-M918 are inside the TMC2130 compile guard. Thus these commands cannot program TMC2209 VREF or driver registers; current remains a physical carrier adjustment.
- The generic non-TMC LCD silent-mode menu was still visible even though F6 has neither motor-current PWM outputs nor a TMC driver mode interface. Its action only cycled the EEPROM `EEPROM_SILENT` byte and called `st_current_init()`, whose current-control body is compiled only when `MOTOR_CURRENT_PWM_XY_PIN` exists. On F6 that function is a no-op, so the menu promised a power/noise mode change that could not happen.
- Corrected both LCD menu entry points (Settings and Tune) to show the driver power-mode menu only when TMC2130 control or a motor-current PWM interface is actually present. This does not change EEPROM layout or motor control behavior; it removes a misleading UI option from the standalone-driver F6 target.

## Runtime audit: SD print lifecycle

- LCD file selection validates the selected G-code tail, then queues M23 and M24. M23 opens the filtered G-code file; M24 checks filament presence, resets per-print statistics for a fresh file, marks the card as printing and starts the print timer. The optional MMU-specific filament handling remains conditional on MMU2 being enabled.
- Pause uses the common RAM save/restore path. Before aborting the planner, it snapshots the SD byte position and subtracts commands already buffered in the planner and command queue. It then stops SD streaming without closing the open file. Resume restores the saved position, re-enables SD streaming, restores temperatures/fan/motion state and continues. This is the intended pause/resume mechanism and has no TMC2130 dependency.
- Stop/abort clears the saved-print state and aborts planner/command-queue work; the LCD stop sequence performs the finishing/cooldown path. Normal SD completion synchronizes motion, closes the file, marks the printer state as SDPrintingFinished and applies the configured stepper-release behavior.
- No F6-specific change was made to `CardReader::release()` or SD-card removal semantics. Preserve the existing Prusa behavior; do not use card removal as an emergency stop. Validate ordinary card insertion, file selection, printing, pause/resume and end-of-file handling with a known-good card.

## Final F6 pin-map/source cross-check

- The final active F6 map is internally consistent with the target-specific source paths reviewed: X/Y/Z/E STEP/DIR/ENABLE; X/Y MIN switches and Z_MIN/SuperPINDA; hotend heater D5 / ADC12; bed heater D8 / ADC15; part fan D44; hotend fan D45; beeper D37; LCD D16/D17/D23/D25/D27/D29; encoder D31/D33/click D35; kill D41; SD detect D49 and SPI D50-D53; IR filament sensor D62; software I2C D20/D21.
- Timer ownership, output-compare disconnection and GPIO/software-PWM fan selection are documented in the earlier timer audit. The analog A12 vs digital D12 naming overlap is intentional; the unused A7 probe-thermistor alias conflicts with D61/Y_DIR only if the disabled `PINDA_THERMISTOR` option is enabled.
- This repository's local board identifier is `BOARD_FYSETC_F6` (1142 in `boards.h`), which selects `pins_FYSETC_F6.h`. This is the board enum used by this Prusa firmware fork; it is distinct from the `BOARD_FYSETC_F6_14` identifier in FYSETC's separate Arduino/Marlin addon instructions.
- The board header describes F6 1.3/1.4, but the user's board is F6 V1.4. Firmware source confirms the MCU pin mapping; it cannot establish connector orientation, board-revision copper routing, jumper electrical state, MOSFET polarity or peripheral power levels. Those remain hardware verification items.


### M42/M226 pin access

- The shared `SENSITIVE_PINS` list is left unchanged from upstream Prusa. This port does not add a global G-code pin-access policy or expand the generic protected-pin list.



## Runtime audit: thermal fault state and recovery latch

- The temperature-manager ISR clears the per-cycle `assert` bit before checking raw thermistor limits and runaway state. If a fault remains present, the relevant checker calls `set_temp_error()` again; that immediately disables both heater targets/outputs and forces the hotend fan on. If the measured condition clears, the persistent `error` bit is not cleared for the ordinary min/max/preheat/runaway cases.
- The foreground `manage_heater()` handles the latched error at the temperature-manager sampling cadence. New target-temperature requests are blocked while the error state remains active. A cleared MINTEMP input is only acknowledged through the hysteresis automaton; it deliberately does not clear the fault or permit a print to resume. MAXTEMP and runaway handlers continue through the hard-stop path.
- `ThermalStop()` is called repeatedly while a raw thermal failure remains asserted, but the underlying stop operation is guarded by the global stopped state. The hard-stop path disables heaters, cancels saved-print state, aborts the planner and command queue, and stops the print timer. The error notification is not a recovery mechanism; a restart is required for the ordinary F6 thermal errors.
- The F6 target does not compile the thermal-model recovery branch. Do not infer recoverability from the generic thermal-model code that exists in the shared source tree.
- No new thermal-state code change was made in this audit. The existing hard-stop/latch behavior is intentional and should remain conservative.

## Runtime audit: LCD stop, thermal stop and cooldown sequencing

- The LCD's explicit Stop Print confirmation calls the shared `print_stop()` path. Its normal conditional-stop mode cancels blocking heat-up waits and aborts queued/planned print work, but deliberately leaves heater targets available while the finishing routine performs its safe finishing motion.
- Once planner motion is drained and no homing operation is active, the LCD command state advances to `lcd_print_stop_finish()`. That routine stops the print timer, saves statistics, performs the configured Z lift and XY park when axes are known, then calls `lcd_cooldown()`. Cooldown disables both heaters and turns off the part-cooling fan; the automatic hotend-fan policy is restored through the normal fan state handling. Steppers are then released and the pause state cleared.
- Thermal faults use the unconditional stop path instead: heater shutdown occurs immediately before planner/queue abort. The later finishing handler checks `get_temp_error()` and does not restore normal print-fan/automatic-fan state; it then runs cooldown and releases steppers. The F6-specific immediate bed GPIO-low change is part of this first shutdown stage.
- This is a source-level sequencing review. It does not prove that the F6's physical heater MOSFETs, fan outputs or mechanics behave correctly. The first stop/cooldown test must be performed with the printer attended and with verified temperature readings and axis directions.
- No change to stop semantics was made. In particular, do not convert the normal LCD stop to an unconditional stop without reviewing its intended park/cooldown behavior.

## Runtime audit: digital IR filament runout and SD pause/resume

- The selected F6 sensor mode is the digital `FSENSOR_IR` implementation. It configures D62/PK0 as an input with pull-up; the current implementation treats a low input as filament present and polls for insertion/removal events from the normal firmware loop.
- On a qualifying removal event, when runout detection is enabled and a print or planned motion is active, `filRunout()` disables further runout/autoload events, snapshots print state through `stop_and_save_print_to_ram()`, restores the saved print position/temperatures and queues `M600` at the front of the command queue. The save operation aborts buffered print work and preserves the SD file position; the restore path reopens streaming from the saved position after the filament-change sequence has been queued.
- Insertion events do not start autoload during an active print, while motion is planned, during the wizard, or while the MMU is in control. The runout path also suppresses duplicate events while a saved-print state or another filament action is active.
- This is the inherited Prusa filament-change flow, not a bespoke F6 implementation. It is independent of TMC2130 features, but its correctness depends on the physical IR sensor polarity, idler mechanics, SD read stability and the shared pause/restore motion code.
- Hardware validation must confirm that D62 changes only when the idler/filament state changes, that the sensor reports filament present at idle, and that a controlled runout during a supervised SD test enters M600 and resumes at the correct file position after filament reload. Do not use card removal as a substitute for runout testing or as an emergency stop.
- No runout code change was made in this audit. A failure in the above physical test should be investigated against the actual sensor wiring and pause/restore trace before changing the generic filament workflow.

## CI verification: latest sensitive-pin and documentation commits

- GitHub Actions run 54, source commit `313539ac9d327134e3cd24454a854cb6862c9235`, passed the English target and all selected language variants: https://github.com/R0peE/Prusa-Firmware-MKS-GEN-L/actions/runs/52957181621
- GitHub Actions run 55, source commit `0c175e799ec437afb73dd0d55a2a4291bdeaebc3`, passed the English target and all selected language variants: https://github.com/R0peE/Prusa-Firmware-MKS-GEN-L/actions/runs/52957199753
- GitHub Actions run 56, documentation commit `79088c54cfa13918492e61d032d9305f15f2dff0`, passed the English target and all selected language variants: https://github.com/R0peE/Prusa-Firmware-MKS-GEN-L/actions/runs/52957216205
- These results establish compile and artifact-workflow success for the corresponding commits; they are not hardware validation.



## Runtime audit: startup GPIO and timer output states

- `setup_killpin()` configures the F6 kill input D41 as input with pull-up. LCD initialization similarly configures the encoder inputs and SD-detect D49 with pull-up; the SD detect logic is active-low. The selected digital IR filament sensor is initialized later in startup on D62 with its pull-up enabled.- `soft_pwm_init()` configures the hotend heater D5, bed heater D8 and part-cooling fan D44 as outputs. On an AVR reset their output latches start low; the software-PWM state starts at zero and the heater PID targets are zero unless a later command requests heat. This is the source-level startup expectation, not a measured power-on waveform.
- `timer4_init()` configures the beeper D37 and the F6 hotend-fan D45 as outputs. Timer4 compare outputs are initialized disconnected; the F6 fan path subsequently uses direct GPIO on D45, so Timer4C/OC4C cannot drive D8. The temperature manager configures Timer5 in CTC mode and explicitly disconnects compare outputs A/B and, through the F6 `TEMP_TIM_DISABLE_COMC` option, channel C. This preserves D44/D45 as GPIO/software-PWM outputs rather than letting Timer5 hardware compare logic take ownership.
- F6 has no active `PS_ON_PIN`, `SUICIDE_PIN` or `CONTROLLERFAN_PIN`; `setup_powerhold()` therefore does not configure a PSU latch or switch the external supply. D41 kill input is a firmware stop/reset request, not a mains/DC disconnect.
- No active duplicate assignment or timer ownership conflict was identified in the startup paths reviewed. Physical output polarity, MOSFET behavior, connector mapping and power-up transients remain unverified on the F6 V1.4 board. Before connecting heaters, verify D5/D8 remain inactive at reset and idle, and verify D44/D45 and D37 independently with safe loads.


## Bed-heater PWM routing: why OLD_BED_HEATER is required

- The F6 does not need a special bed MOSFET driver or unusual heater polarity. Its board documentation describes a dedicated heated-bed MOSFET output and a separate bed power input; the firmware F6 pin map assigns the bed control signal to D8/PH5.
- FYSETC specifies a main power input rated 12–24 V / 10 A max and a separate BED IN rated 12–24 V / 15 A max; BED OUT is also rated 15 A max. The user has confirmed that the original 12 V MK2.5S supply is retained and that both the F6 main input and separate BED IN are wired to that PSU. This confirms the reported wiring arrangement, not the measured voltage at the board or the behavior of the bed output under load. Do not infer the voltage from the schematic's `+24V` net label. Measure the bed output with the heater disconnected before the first powered test.
- The inherited Prusa heatbed-noise-suppression implementation is hard-wired to ATmega2560 Timer0 channel B (OC0B). `timer02.c::timer0_init()` configures OC0B and enables the Timer0 overflow ISR; `heatbed_pwm.cpp` modulates OCR0B through its edge-ramping automaton. On the ATmega2560, OC0B is D4/PG5, whereas D8 is PH5/OC4C. Thus the stock Prusa Timer0 bed waveform is routed to D4, not to the F6's D8 bed MOSFET input.
- The normal fast software-PWM branch in `temperature.cpp::soft_pwm_core()` does not otherwise switch `HEATER_BED_PIN`. The `OLD_BED_HEATER` block supplies the missing GPIO switching on the actual configured bed pin, using the existing Timer2 software-PWM interrupt and `soft_pwm_bed` duty value. This is why removing the define makes the bed remain off: the PID still computes a duty, but the F6 output pin is not driven by that path.
- Timer4 channel C is also D8. Timer4 is already used by the shared beeper/tone implementation, and the original hotend-fan PWM assumption also targeted OC4C. The F6-specific hotend-fan GPIO correction prevents Timer4C from taking control of D8. The legacy bed GPIO method therefore avoids relying on Timer4 hardware PWM and avoids that timer conflict.
- Follow-up hardening: when `OLD_BED_HEATER` is active, `timer0_init()` now disconnects OC0B and disables the Timer0 heatbed overflow interrupt instead of producing a bed-PWM waveform on D4, which the F6 V1.4 schematic also routes to the AUX-3 header. It leaves the Arduino Timer0 counter/timebase configuration intact; system time is provided by Timer2 in this firmware.

- The shared `bedPWMDisabled` flag is now declared and defined `volatile`, because it is written by the foreground MBL calibration path and read asynchronously by the heater PWM interrupt paths.
- The legacy bed GPIO path now also honors `bedPWMDisabled`: it holds the physical bed output in its current state during the brief PINDA/MBL measurement window, matching the intent of the stock heatbed PWM automaton. Previously, the old path ignored this flag, so the MBL interference-suppression request did not freeze the actual F6 bed output.
- This is a pin/timer-routing difference, not evidence of a different MOSFET topology. The MOSFET remains a power switch; firmware PWM is the logic signal driving its gate circuit. Confirm actual D8 switching and bed heating with the heater disconnected or a safe test load before connecting the MK52 bed. The board's separate bed supply, current rating, connector wiring and MOSFET thermal condition must be checked independently.


## Follow-up audit: output-latch initialization and timer ownership

- The F6 hotend-fan output D45 is configured as a GPIO output in `timer4_init()`, because this target drives that fan directly rather than through Timer4C. The beeper retains its existing initialization. Heater and part-cooling pin initialization otherwise remains the upstream Prusa sequence; no generic output-latch preloading was added. Thermal management controls the hotend fan at its configured threshold or on a fault.
- Timer ownership was rechecked in the active F6 configuration: Timer1 remains the stepper pulse scheduler; Timer2 supplies system time and the software-PWM ISR; Timer4 supplies beeper tone interrupts while F6 hotend-fan control stays on D45 GPIO; Timer5 runs the temperature-manager CTC interrupt. Timer5 compare outputs A/B are disconnected by the generic temperature setup, and channel C is explicitly disconnected by the F6 `TEMP_TIM_DISABLE_COMC` option because OC5C is D44, the part-cooling fan pin.
- `soft_pwm_init()` configures the heater and fan GPIOs before calling `timer0_init()`; with `OLD_BED_HEATER`, Timer0 OC0B and its overflow interrupt are then disconnected/disabled, and the Timer2 software-PWM interrupt is enabled for the actual D8 bed output. The F6 Timer4C fan route is also bypassed, so D8 is not shared with the hotend fan or beeper.
- This remains a source-level startup review. Verify heater outputs stay inactive through reset/boot and idle with a meter or scope before connecting the MK52 bed or hotend cartridge. Source-level pin initialization cannot prove board-level MOSFET polarity, bootloader behavior on the actual unit, or transient behavior under power sequencing.

## CI regression coverage for shared legacy bed-PWM code

- The existing MKS GEN L MK2.5S variant also defines `OLD_BED_HEATER`. Because the Timer0 initialization and legacy bed software-PWM path are shared source, the build workflow now compiles the existing `MK25S-MKS-GEN-L` English target as a regression check in addition to the F6 English and selected-language builds.
- A successful regression build will establish compile compatibility for that target, not physical bed-heater compatibility or full functional validation.


## SuperPINDA compensation UI consistency

- The F6 target has no `PINDA_THERMISTOR` input. The stock `has_temperature_compensation()` implementation is compiled only when `PINDA_THERMISTOR` is defined; the LCD SuperPINDA override byte is consulted only inside that function.
- F6 previously defined `PINDA_TEMP_COMP`, which exposed the Settings → SuperPINDA toggle and its EEPROM write function despite the runtime compensation predicate being absent. That made the visible toggle ineffective and misleading on this target.
- The F6 variant does not define `PINDA_TEMP_COMP`, so the unsupported SuperPINDA override toggle is not exposed in the LCD menu.
- F6 defines `DISABLE_PINDA_TEMP_COMPENSATION`. The compile-time target guard excludes the legacy thermistor-less G80 preheat/retry and post-mesh Z-offset application, and removes the G75/G76 temperature-interpolation/calibration G-code cases and LCD helper entry points. M861 remains limited to builds with `PINDA_THERMISTOR`, which F6 does not enable.
- The EEPROM fields `EEPROM_TEMP_CAL_ACTIVE` and `EEPROM_PROBE_TEMP_SHIFT` remain allocated and initialized for shared-layout compatibility, but F6 does not read or apply their legacy bed-temperature compensation values. SuperPINDA's own internal temperature compensation remains responsible for probe stability; other board variants retain their existing behavior.


## Stepper startup behavior

- The shared Prusa `st_init()` sequence is preserved; no F6-specific rewrite of stepper initialization is required. The F6 uses the existing active-low driver-enable logic and the board's normal STEP/DIR interface.
- On first power-up, verify that all four drivers remain disabled until a commanded move and that no axis twitches during reset/startup. This is a hardware check, not a reason to alter the shared initialization sequence without evidence.



## Runtime audit: startup recovery and first-boot behaviour

Source-reviewed against the active F6 feature branch. No EEPROM was erased or modified on physical hardware.

- Startup explicitly disables any watchdog state inherited from the bootloader before initializing timers and the LCD. The F6 watchdog configuration then uses the longer board-specific timeout during software reset/startup and switches to the normal four-second runtime watchdog after initialization. This avoids inheriting a stale watchdog from an older bootloader; it does not prove the actual bootloader's reset behavior on the target board.
- The firmware checks the stored printer type and motherboard type separately. A printer-type change resets the M500 motion/configuration settings to compiled defaults. A motherboard-only change displays the board-change confirmation but preserves the existing M500 settings. Because the F6 target intentionally keeps the MK25S printer type and the existing M500 layout/version is still `V2`, moving an already-configured MK25S EEPROM from RAMBo to F6 can retain user-customized M92 steps/mm, feedrates and accelerations. Before any motion after a board change, inspect M503 and explicitly confirm X/Y/Z/E steps/mm are 100/100/400/133 for the selected 1/16 external STEP configuration. Do not assume the board-change prompt resets motion settings.
- The M500 record still has the legacy `axis_ustep_resolution[4]` field. In a non-TMC build it defaults to 16 but is not applied to the F6 carrier pins; the F6 MS1/MS2 macros are disabled and physical socket/carrier configuration determines the external STEP resolution. The EEPROM record size remains guarded at 209 bytes and its version remains `V2`; no record-layout migration was introduced.
- On erased EEPROM, the wizard-active byte is initialized to 1 and the calibration-status migration initializes an unknown status conservatively. The normal first-boot wizard then runs. Firmware-version upgrades can resume missing wizard steps through the Restore state. The startup call to `factory_reset()` is only a boot-time encoder-hold check; it does not erase EEPROM during an ordinary boot.
- The filament sensor is initialized before the later `eeprom_init()` call. On blank EEPROM, erased sensor enable/autoload/runout bytes are truthy and are interpreted by this firmware as the enabled defaults; the action sentinel is normalized to Continue. Existing stored 0/1 settings are preserved. No initialization-order change was made.
- The F6 target does not define `UVLO_SUPPORT`. Consequently, the power-panic interrupt and saved-motion recovery implementation in `power_panic.cpp` is excluded, and the startup recovery prompt/automatic resume block is not compiled. A pending UVLO record from another firmware is not a supported F6 recovery source. Power loss during a print will not resume the print automatically; the printer must be treated as requiring a fresh, supervised startup and homing sequence.
- The setup code still initializes the generic UVLO EEPROM bytes to defaults for shared-firmware compatibility, but this does not enable the UVLO feature. No power-loss detection input or hardware power-fail signal is assigned in the F6 pin map.
- The F6-specific `DISABLE_PINDA_TEMP_COMPENSATION` guard excludes the legacy thermistor-less G80 preheat/retry and Z-offset application code. Old `EEPROM_TEMP_CAL_ACTIVE` and probe-temperature-shift values are therefore ignored on F6, including values carried over from a previous MK25S firmware. The EEPROM bytes remain allocated so the common EEPROM layout is unchanged.
- The firmware's ordinary watchdog reset path is not a print-recovery mechanism. With UVLO disabled, a watchdog reset or brownout restarts normal setup; it does not restore an SD print's saved planner state. Do not treat a reset as a pause/resume operation.

### First-boot / board-change operator checks

1. Before enabling heaters or moving motors, inspect the startup board/printer confirmation and verify the intended MK25S/F6 identity.
2. Query `M503` and verify X/Y/Z/E steps/mm are 100/100/400/133. Check other retained M500 motion settings against the intended baseline; do not blindly import unknown RAMBo tuning.
3. Confirm the wizard starts on blank EEPROM and that calibration status is not being mistaken for completed physical calibration.
4. Verify filament sensor present/absent logic independently; a successful non-MMU self-test does not prove the sensor wiring.
5. Expect no power-panic print recovery on F6. After an unexpected reset, inspect the machine, clear any unsafe state, and home only after endstop/probe signals and motor directions have been validated.

These findings are source-level behaviour checks. They do not establish safe hardware power-up, reliable EEPROM retention, correct physical sensor polarity, or safe motion/heating.



## Runtime audit: MBL, pause/resume and filament change

- G80 requires known XYZ positions. It queues G28 and re-queues G80 when positions are unknown. The existing Prusa mesh-leveling and probe-failure recovery logic is retained unchanged; no F6-specific G80 abort/recovery rewrite is required.
- The normal G80 path performs the stock mesh probing and activation sequence. F6-specific validation is limited to confirming SuperPINDA input behavior, probe offsets, Z motion and successful completion of the MK25S 7x7 mesh.
- LCD/SD pause uses `stop_and_save_print_to_ram()`: it snapshots the SD byte position or host line number while subtracting commands already buffered in the planner and command queue, aborts planned motion, clears queued commands, records the current position/temperature/fan/feed state, and marks the print as saved. Resume first checks thermal/fan errors, restores targets and fan state, moves back to the saved position, restores the SD/host stream position, clears the saved state and UVLO markers, then returns control to the main loop.
- The USB pause menu is a host-mediated pause request; it does not create the same internal saved-position snapshot until the host sends the firmware pause command. The LCD/SD pause path is therefore not interchangeable with an external host pause handshake.
- M600 takes a partial in-RAM print-state backup before its filament-change moves and clears that partial backup after returning to the print position. When invoked while an existing print pause is active, it uses the already-saved print state and preserves the paused state rather than automatically resuming the job. The routine restores the original E coordinate, XY/Z position and feed multiplier after the filament operation. This is source-level behaviour; MMU-specific sequences and physical filament sensor behaviour remain hardware-dependent.
- Normal print stop cancels saved-print state, aborts planner/queue motion, closes an open SD file, disables mesh compensation and schedules the main-loop stop-finish sequence. The finish sequence performs the normal park/cooldown and stepper-release actions. Hard thermal stop is intentionally different: heater outputs are shut down immediately and the planner is hard-aborted; recoverable thermal faults may create an internal pause, while fatal faults stop without recovery.
- No F6-specific changes were made to pause/resume sequencing, M600 motion, host handshake, or thermal-stop policy. These remain inherited Prusa behavior and should be validated on the actual F6 hardware.

### Runtime validation still required

1. Run a normal G80 mesh calibration after supervised homing and verify all MK25S 7x7 points complete with repeatable SuperPINDA triggering.
2. Run a supervised SD pause/resume and verify the resumed toolpath continues from the expected location without a duplicated or skipped segment.
3. Exercise host-mediated pause/resume separately from LCD pause/resume.
4. Exercise M600 during an SD print and while already paused; verify the print remains paused in the latter case and that E/XY/Z return to the expected position.
5. Trigger a controlled thermal-fault simulation only through a safe test procedure; confirm recoverable thermal pause and fatal thermal shutdown remain distinct.

These checks have not been performed on the physical F6 printer. CI compilation does not validate motion-state recovery or physical stop timing.


## Final source pass: LCD kill input and SD initialization

- **LCD/encoder:** the F6 pin header maps the 20x4 controller signals and encoder pins to the values listed in the schematic cross-check. `ultralcd_init()` configures encoder A/B and click as inputs with pull-ups. No F6-specific code change is indicated by this review.
- **Kill input D41:** `setup_killpin()` configures D41 as an input with pull-up. The main inactivity loop polls it and calls the existing `kill()` path only after the active-low input has accumulated the stock debounce threshold. It is not interrupt-driven and is not a hardware power disconnect or substitute for an emergency stop. The implementation is internally consistent with the active-low input convention; no board-specific change is justified by source inspection.
- **SD interface:** `SDSS=53` selects the ATmega2560 hardware SPI SS pin; the SD library initializes the SPI bus on D50/D51/D52 and uses D53 as chip select. `ultralcd_init()` configures D49 card detect as input with pull-up. Because `SDCARDDETECTINVERTED` is undefined for this target, `IS_SD_INSERTED` treats a low D49 reading as card-present. The SD mount path calls the normal SdFat initialization and filesystem mount sequence. No F6-specific source defect was found.
- **Physical boundary:** source review cannot establish the actual LCD cable orientation, card-detect switch polarity, connector continuity or SD socket power/level behavior. These are bring-up checks, not reasons for speculative firmware changes.

This completes the source-level review of the remaining LCD kill and SD initialization interfaces. The outstanding work is physical validation on the assembled printer.


## Constraints for future maintenance and AI-assisted changes

This section is normative for anyone (human or AI-assisted) modifying this port. The goal is a faithful MK2.5S port to the FYSETC F6, not a redesign of Prusa firmware.

### Preserve upstream behaviour

- Treat the official Prusa MK25S implementation as the behavioural baseline; preserve its established motion, homing, calibration, wizard, self-test, G-code, pause/resume, SD-print and thermal-fault flows.
- Make the smallest change that addresses a demonstrated FYSETC F6 hardware or build incompatibility, and prefer board/variant-specific definitions and compile-time guards over changes to shared runtime logic.
- Do not add generic defensive checks, broad refactors, cleanup, new abort/recovery semantics, or speculative safety hardening merely because they appear desirable; require a concrete F6-specific failure or documented hardware constraint.
- Do not change another board's behaviour as a side effect; retain the MKS GEN L build as a regression target for shared-source changes.
- Do not change EEPROM record layout/version or reinterpret legacy fields unless a separately reviewed migration is genuinely required.

### F6 hardware constraints that must remain explicit

- Target the FYSETC F6 V1.4 / ATmega2560 and the original MK2.5S 12 V electrical system described in the user-confirmed hardware section; do not infer supply voltage from schematic net labels.
- Keep the four driver interfaces as ordinary STEP/DIR/ENABLE standalone drivers; no UART/SPI communication, TMC2130 features, sensorless homing, StallGuard, firmware current control, or runtime microstep switching is part of this target.
- Treat the current user-accepted driver socket configuration and 1/16 external STEP resolution as settled; do not reopen jumper/MS1/MS2 research unless the user reports a hardware change or a concrete fault.
- Keep the F6-specific timer ownership and output routing intact: Timer1 stepper scheduling, Timer2 system time/software PWM, Timer4 beeper, and Timer5 temperature management; verify a real timer/pin conflict before changing ownership.
- Retain the F6 `OLD_BED_HEATER` software-PWM route to D8/PH5; the inherited Timer0 OC0B output is D4/PG5 and is not the F6 bed output. Preserve the F6-specific Timer0 OC0B/overflow shutdown and the bed-disable behaviour used during mesh/PINDA measurements.
- Keep part cooling on D44/PL5 and the hotend fan on D45/PL4; the latter is direct GPIO on this target. FAN2/D46 remains unassigned and must not be repurposed without confirmed wiring and an explicit decision.
- Keep fan RPM checking disabled unless the required F6 tachometer wiring and interrupt implementation are demonstrated; do not infer fan-check capability from another board variant.
- The SuperPINDA is a digital Z_MIN probe with no thermistor output on this setup; keep the PINDA thermistor channel and legacy bed-temperature-based compensation disabled. Do not map the A7 alias because it conflicts with F6 Y direction D61.
- Preserve the verified F6 LCD/encoder, kill, SD SPI/card-detect and filament-sensor pin mappings; source agreement is not a substitute for checking physical connector orientation and signal polarity during bring-up.
- Leave the shared upstream M42/M226 sensitive-pin policy unchanged; do not expand global protected-pin lists for this port without a demonstrated F6-specific requirement.

### Evidence and validation rules

- Before proposing a hardware-related code change, identify the exact source path, pin/timer/peripheral involved, the F6-specific reason it is wrong, and the authoritative evidence (F6 V1.4 schematic, vendor pin header, measured behaviour, or reproducible build failure).
- Keep source-verified facts, user-confirmed wiring/settings, and physically measured/validated behaviour clearly distinguished; never present a schematic cross-check or successful compile as hardware validation.
- After source changes, build `MK25S-FYSETC-F6_ENGLISH`, `MK25S-FYSETC-F6-All-Languages`, and `MK25S-MKS-GEN-L_ENGLISH` when shared code is affected; inspect CI results and report exactly what passed.
- Do not flash or run the printer solely because a build succeeds; heater, thermistor, endstop, probe, motor direction, fan and connector checks remain controlled hardware bring-up tasks.
- Keep documentation aligned with the actual code and current hardware decisions; remove stale claims when behaviour is reverted, and do not describe unverified hardware assumptions as facts.

When an AI assistant is asked to continue this project, it should read this document and the relevant active source files first, state the narrow F6-specific rationale for each proposed code change, and avoid changing unrelated Prusa behaviour. If no concrete F6-specific defect is found, the correct outcome is to leave the firmware unchanged and document the audit result.
