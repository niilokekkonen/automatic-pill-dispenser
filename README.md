# Automatic Pill Dispenser

Firmware for a Raspberry Pi Pico W-based automatic pill dispenser, written in C with the Raspberry Pi Pico SDK. The project was completed at Metropolia University of Applied Sciences (Metropolia UAS).

## How it works

The Pico runs a state machine with boot, calibration, waiting, dispensing, and recovery states. It reads button/input events and coordinates the stepper motor, EEPROM storage, LoRa module, and LEDs. Debug and command-line interaction use the UART serial interface.

## Requirements

- Raspberry Pi Pico SDK installed and `PICO_SDK_PATH` set to its location
- CMake and an ARM embedded C toolchain (the Pico SDK toolchain file)
- Raspberry Pi Pico W and the project's peripherals

## Build

From the repository root, configure and compile:

```sh
cmake -S . -B build
cmake --build build
```

This produces `build/pill_dispenser.uf2` (along with ELF and other build outputs).

## Flash and run

1. Hold the Pico W's **BOOTSEL** button while connecting it to your computer over USB.
2. Copy `build/pill_dispenser.uf2` to the mounted `RPI-RP2` drive.
3. The board reboots and starts the firmware. Connect a UART serial terminal to view output and use the firmware's console commands.

The project configures standard I/O for UART, not USB; connect to the configured UART pins and use the baud rate expected by your setup/firmware.

## Using CLion

1. Install the Pico SDK and ARM embedded toolchain, and set `PICO_SDK_PATH` in your environment.
2. Open the repository root (the directory containing `CMakeLists.txt`) in CLion.
3. Let CLion configure the CMake project. If needed, set the CMake profile/toolchain to use the Pico SDK's toolchain file and an appropriate generator (for example, Ninja).
4. Build the `pill_dispenser` target. Flash `build/pill_dispenser.uf2` using the BOOTSEL steps above.

## Hardware requirements
- **Microcontroller:** Raspberry Pi Pico W
- **Stepper Motor:** 4-wire unipolar/bipolar stepper motor (half-step sequence)
- **Optical Fork Sensor:** Wheel home/calibration position detection
- **Piezo Sensor:** Pill drop detection
- **Storage:** External I2C EEPROM (device state and event log persistence)
- **Communication:** LoRaWAN radio module & UART serial console
- **User Interface:** Push buttons (`SW0`, `SW1`) and three status LEDs

The CMake project targets the Pico W. Check the pin definitions and hardware setup in `inc/` before connecting peripherals. Configure any project-specific LoRa credentials/settings in the appropriate local configuration; do not commit secrets.

## Project diagram
![Project diagram](diagram.png)
