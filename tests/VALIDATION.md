# Validation Checklist

## Confirmed during development

- [x] ESP32-S3 identification
- [x] Factory firmware backup
- [x] Development environment established
- [x] Manufacturer display compilation
- [x] LCD operation
- [x] Original diagnostic interface
- [x] Capacitive touchscreen operation
- [x] V2.1 installation reported successful

## Release validation

- [ ] Rebuild published source from a clean environment
- [ ] Verify all V2.1 touchscreen windows
- [ ] Verify CAN termination disabled
- [ ] Verify OBD-II cable continuity
- [ ] Verify signal ground compatibility
- [ ] Verify passive CAN reception
- [ ] Establish ECU communication
- [ ] Confirm actual VIN
- [ ] Compare RPM with reference scanner
- [ ] Compare coolant temperature
- [ ] Compare ECU voltage
- [ ] Compare stored DTCs
- [ ] Compare pending DTCs
- [ ] Compare permanent DTCs
- [ ] Compare freeze-frame data
- [ ] Compare emissions readiness
- [ ] Validate ISO-TP sequence handling
- [ ] Validate SD card CSV contents
- [ ] Verify communication-loss behavior
- [ ] Verify CAN error protection
- [ ] Verify safe shutdown

## Planned first vehicle

2010 Ford Focus.

Initial protocol candidate: 11-bit CAN, 500 kbps.

Record actual results before publishing a stable vehicle-tested release.
