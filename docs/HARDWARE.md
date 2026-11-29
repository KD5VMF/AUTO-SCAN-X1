# Hardware and Wiring

![Wiring](../assets/wiring.svg)

## Hardware configuration

| Function | Assignment |
|---|---|
| TWAI TX | GPIO15 |
| TWAI RX | GPIO16 |
| Touch controller | GT911 |
| Touch interrupt | GPIO4 |
| I2C SDA | GPIO8 |
| I2C SCL | GPIO9 |
| SD MOSI | GPIO11 |
| SD clock | GPIO12 |
| SD MISO | GPIO13 |
| I/O expander | CH422G |

Assignments are based on the manufacturer's supplied examples used during development.

Verify against the schematic for the exact hardware revision before wiring.

## OBD-II connector

![Pinout](../assets/obd2-pinout.svg)

Connect CAN-H and CAN-L to the board's CAN transceiver terminals, not directly to ESP32 GPIO pins.

Verify signal ground compatibility.

Do not assume that wire colors correspond to standard pin assignments. Use a continuity meter with the cable disconnected.

## CAN termination

Switch the onboard CAN termination OFF.

With the scanner unpowered and disconnected from the vehicle, check resistance between CAN-H and CAN-L. Approximately 120 ohms may indicate that termination remains enabled.

## Power

Use a separate USB power bank for initial testing.

Leave OBD-II pin 16 insulated and disconnected.

Permanent automotive power installations require suitable fusing, reverse polarity protection, voltage regulation and automotive transient protection.

## First connection

Park safely, turn the ignition off, and verify all wiring before making the connection.

Turn ignition on with the engine off after connecting.

Use the touchscreen to select the verified vehicle protocol and manually initiate ECU communication.

Disconnect immediately if unexpected dashboard warnings, network faults or abnormal vehicle behavior appear.
