# AUTO-SCAN X1 Operating Manual

![Interface](../assets/interface.svg)

## Startup

Power on the scanner.

The scanner starts without an active ECU connection. Missing sensor values should appear as unavailable rather than simulated measurements.

## Connect to a vehicle

1. Complete the hardware safety checklist.
2. Turn ignition on without starting the engine.
3. Open Settings.
4. Select the appropriate CAN protocol.
5. Press CONNECT ECU.
6. Open Vehicle Info to inspect connection status.
7. Open Digital Dashboard to inspect live sensor values.

For the planned 2010 Ford Focus test, the initial protocol candidate is 11-bit CAN at 500 kbps.

## Diagnostic windows

| Window | Purpose |
|---|---|
| Digital Dashboard | Primary engine and vehicle values |
| Analog Gauges | RPM and vehicle speed |
| Engine Data | Engine operating measurements |
| Fuel System | Fuel trims, level and pressure |
| Temperatures | ECU-reported temperatures |
| Electrical | Control module voltage |
| Trouble Codes | Modes 03, 07 and 0A |
| Freeze Frame | Selected captured fault conditions |
| Emissions | Check-engine light and readiness |
| Live Graphs | Recent RPM and speed readings |
| CAN Analyzer | CAN traffic and error statistics |
| Data Recorder | CSV data recording |
| Vehicle Info | VIN, protocol and responding ECU |
| Settings | Connect, disconnect, protocol and units |
| System Info | ESP32 system information |

## Trouble codes

Stored codes describe confirmed diagnostic conditions.

Pending codes may represent faults that have not yet met confirmation requirements.

Permanent codes are retained according to ECU emissions-monitoring rules.

A trouble code indicates a detected condition. It does not automatically identify the component that must be replaced.

An unsupported request or missing response does not mean that the vehicle has no faults.

## Emissions readiness

READY indicates a completed supported monitor.

NOT READY indicates an incomplete monitor.

Unsupported monitors must not be interpreted as faults.

The scanner does not certify that a vehicle will pass an official emissions inspection.

## Recording data

Insert a compatible microSD card and establish an ECU connection.

Open Data Recorder and start recording.

Files use CSV format and uptime timestamps. Missing or stale sensor readings are left blank.

Stop recording before removing the card or disconnecting power.

## Troubleshooting

### No ECU response

- Verify ignition status.
- Verify CAN-H and CAN-L continuity.
- Verify the ground reference.
- Verify CAN termination is disabled.
- Confirm the vehicle's protocol.
- Inspect CAN error statistics.

### Some sensors show --

The vehicle may not support those PIDs, or the readings may have timed out.

### Touchscreen not responding

Confirm ESP_OPEN_TOUCH is set to 1 in the manufacturer board configuration.

### SD card failure

Verify card compatibility, filesystem and wiring. Stop recording before removing the card.

## Shutdown

Stop recording, disconnect ECU communication, and safely remove the scanner.

Do not operate the touchscreen while driving.
