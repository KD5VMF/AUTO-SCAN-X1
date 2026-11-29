<p align="center">
  <img src="assets/banner.svg" alt="AUTO-SCAN X1" width="100%">
</p>

# AUTO-SCAN X1

A standalone touchscreen automotive diagnostic scanner built around the Waveshare ESP32-S3-Touch-LCD-4.3B.

![Version](https://img.shields.io/badge/version-2.1-blue)
![Platform](https://img.shields.io/badge/platform-ESP32--S3-orange)
![Display](https://img.shields.io/badge/display-800x480-cyan)
![Protocol](https://img.shields.io/badge/protocol-OBD--II%20CAN-green)
![Status](https://img.shields.io/badge/status-pre--release-yellow)
![Diagnostics](https://img.shields.io/badge/diagnostics-read--only-brightgreen)

## About

AUTO-SCAN X1 is an independent embedded electronics project designed to provide real automotive diagnostic information without a laptop or smartphone.

The application uses the ESP32-S3 TWAI controller, onboard CAN transceiver, LVGL graphics library and capacitive touchscreen.

No simulated vehicle data is intended to be displayed in Vehicle Edition.

> **Development status:** V2.1 is installed on the development board. LCD and touchscreen operation have been confirmed during development. Actual vehicle communication, electrical compatibility and SD logging have not yet been validated.

## Touchscreen interface

![Interface illustration](assets/interface.svg)

*Illustrative recreation of the interface, not a hardware screenshot.*

## Features

| Feature | Implementation |
|---|---|
| Digital dashboard | Real Mode 01 sensor decoding |
| Analog gauges | RPM and vehicle speed |
| Engine data | Load, airflow, timing and runtime |
| Fuel system | Fuel level, pressure, trims and rate |
| Temperatures | Coolant, intake air and oil |
| Electrical | ECU-reported voltage |
| Trouble codes | Stored, pending and permanent DTCs |
| Freeze frame | Selected Mode 02 data |
| Emissions | MIL status and readiness monitors |
| Live graphs | RPM and speed |
| CAN analyzer | Received frame information |
| Data recorder | MicroSD CSV recording |
| Vehicle information | VIN and ECU identification |
| Settings | Protocol and units |
| System information | Processor and memory information |

Features depend on vehicle support and require validation.

## Hardware

- Waveshare ESP32-S3-Touch-LCD-4.3B
- ESP32-S3 processor configured for 240 MHz
- 800 x 480 LCD
- GT911 capacitive touchscreen
- 16 MB flash
- PSRAM enabled
- Onboard CAN transceiver
- CH422G I/O expander
- Optional microSD card
- OBD-II breakout cable
- Separate USB power supply for initial testing

[Official Waveshare documentation](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-4.3B)

## Wiring

![Wiring diagram](assets/wiring.svg)

![OBD-II connector](assets/obd2-pinout.svg)

| Vehicle OBD-II pin | Connection |
|---|---|
| 6 | CAN-H |
| 14 | CAN-L |
| 5 | Verified CAN reference ground |
| 16 | Leave disconnected for initial testing |

Disable the board's CAN termination resistor before attaching it to an already terminated vehicle network.

Do not connect raw vehicle battery voltage to the USB power input.

## Supported protocol targets

- ISO 15765-4: 11-bit CAN, 500 kbps
- ISO 15765-4: 29-bit CAN, 500 kbps
- ISO 15765-4: 11-bit CAN, 250 kbps
- ISO 15765-4: 29-bit CAN, 250 kbps

Automatic protocol detection is experimental.

## Architecture

![Architecture](assets/architecture.svg)

## Build environment

| Dependency | Version |
|---|---|
| ESP32 Arduino Core | 3.0.6 |
| ESP32_Display_Panel | 1.0.0 |
| ESP32_IO_Expander | 1.0.1 |
| esp-lib-utils | 0.1.2 |
| LVGL | 8.4.0 |

Use the matching Waveshare manufacturer libraries and board configuration.

## Documentation

- [Installation and build guide](docs/INSTALLATION.md)
- [Operating manual](docs/USER-MANUAL.md)
- [Hardware and wiring guide](docs/HARDWARE.md)
- [Development history](CHANGELOG.md)
- [Validation checklist](tests/VALIDATION.md)
- [Third-party software notices](THIRD_PARTY.md)

## Safety and limitations

This project is experimental and is not a certified automotive diagnostic instrument.

It is designed for generic read-only emissions diagnostics. It does not implement ECU programming, actuator control or trouble-code clearing.

CAN FD, DoIP, legacy K-line, J1850 and manufacturer-specific module diagnostics are outside the current scope.

Do not operate the touchscreen while driving. Do not use this device as a replacement for professional diagnosis.

## License

Original application source and documentation are provided under the MIT license, subject to the retained licenses of third-party components.

Manufacturer drivers remain subject to their original licensing terms.

AUTO-SCAN X1 is an independent project and is not affiliated with Waveshare or Espressif.
