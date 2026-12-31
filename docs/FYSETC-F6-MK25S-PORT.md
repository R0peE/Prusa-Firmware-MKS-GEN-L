# FYSETC F6 MK2.5S port — engineering notes

## Scope and non-goals

Target: Original Prusa MK2.5S mechanics and peripherals on a FYSETC F6 V1.4 (ATmega2560), with four StepStick-format drivers operated only through STEP, DIR and ENABLE. The intended driver modules are interchangeable at the firmware interface: TMC2209, TMC2208 or A4988 in standalone mode. No UART, SPI driver configuration, sensorless homing, StallGuard, firmware-controlled motor current, or runtime stealth/normal-mode switching is in scope.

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
- The existing header assigns the LCD, encoder and beeper signals. It defines `FAN_PIN=45`, `FAN_1_PIN=-1`, while the variant assigns the hotend auto-fan to pin 44. These are two distinct outputs in the firmware even though the legacy header only names one as the primary fan.
- There is a fan-output discrepancy to resolve: the old Prusa port assigns part cooling to Arduino pin 45 and hotend cooling to 44, while the FYSETC/Klipper reference labels PL5 (Arduino 44) as the part-cooling fan and PL4 (Arduino 45) as the hotend fan. Do not change these assignments until the V1.4 schematic and actual connector wiring confirm which is correct.
- The existing variant does not enable `FANCHECK`; its tachometer pin definitions are commented out. Consequently, the current port does not provide Prusa fan RPM checking.
- The existing variant adds `OLD_BED_HEATER` and extends the PWM motor-current configuration condition to include FYSETC F6. These are legacy board-specific behaviors and need to be traced before retaining or removing them.
- The existing variant differs from stock MK25S RAMBo13a in Z endstop polarity, Z direction, E direction, fan-check enablement, hotend auto-fan output, and board current-control configuration. Those differences must not be copied blindly into a new implementation.

### Items requiring schematic-level verification

1. Confirm all F6 V1.4 stepper socket jumper routes and microstep-select pins. FYSETC's documentation distinguishes A4988/DRV8825-style jumper setup from standalone TMC2208 setup (MS1/MS2 selection); TMC2209 carrier compatibility must be verified separately. The firmware should not assume the MS1/MS2 pin macros are correct simply because they exist in the old header.
2. Confirm the F6 V1.4 fan MOSFET outputs, connector labels, PWM capability and any tachometer input routing. Do not enable fan RPM checks until the tach input and interrupt capability are proven.
3. Confirm the LCD EXP1/EXP2 connector orientation and signal mapping against the original MK2.5S LCD.
4. Confirm the exact heater, thermistor and SuperPINDA inputs against the V1.4 schematic, including ADC channel masks and the legacy `OLD_BED_HEATER` path.
5. Confirm the board's motor-current PWM circuitry and pins. The old F6 pin header does not define the RAMBo `MOTOR_CURRENT_PWM_*_PIN` outputs, so the variant's PWM current defaults alone do not provide firmware current control. Keep the new target's motor current hardware-adjusted on each standalone driver module unless the F6 V1.4 schematic proves a supported control path.
6. Confirm SD-card detect and SPI wiring, and the PAT9125/IR filament sensor wiring.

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
