# Known limitations

- Experimental software only. No actual ECU hardware, engine, vehicle, dynamometer, sensors, actuators, or safety behavior were tested.
- Browser engine/vehicle behavior is a simplified JavaScript model, separate from the C99 ECU-output core; this is not full engine physics.
- C99/WASM parity covers 60 recorded vectors and 18 compared fields at absolute tolerance `1e-5`; it is not exhaustive proof for all inputs.
- The C++ wrapper cannot represent five malformed raw integer boolean cases accepted by the C API.
- `INVALID_OUTPUT` was not reproduced with valid test vectors.
- The desktop app and its calibration data were removed from this public candidate; neither is validated/cleared for redistribution.
- GitHub-hosted CI has not run. The Pages deploy workflow is manual only and has not been run.
- Historical snapshots contain no surviving Git authorship metadata; see the README for the owner AI-assistance statement and the publication provenance report.
