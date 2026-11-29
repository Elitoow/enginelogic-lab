# PAVI ECU P0-PC1 — historical scope record

This is a recovered historical scope document for PC1, retained to explain the origin of EngineLogic Lab. It is not a feature validation record. The PowerShell desktop files, UI, calibration, and datalog are excluded from the public v0.1.0 release. Statements below are historical project scope claims and do not mean those desktop features have been tested or approved.

## Historically documented scope

- Windows Forms desktop application with an 800 × 480 base screen.
- Controls described for ignition, start, throttle, load, gear, and clutch.
- A simplified four-cylinder aspirated/turbo virtual engine model.
- Simulated MAP, boost, TPS, RPM, lambda/AFR, temperatures, battery, and speed.
- Initial calculations described for fuel, ignition, dwell, idle, and boost PWM.
- Simulated pump, fan, injectors, ignition, launch, and cut reasons.
- Historical scope also described sensor faults, low voltage, overboost, editable 8 × 8 maps, JSON export, and CSV datalog.
- A C++17 wrapper and automated native tests are present in the public release; this does not imply physical ECU integration.

## Not established by this record

- Physical wheel decoding, ATmega timer accuracy, electrical injector/coil drivers, automotive protections, real ADC/sensor conditioning, or physical USB/CAN.
- Completeness or visual correctness of the excluded desktop workflows.
- Accuracy against a real engine, dyno, or vehicle.
