# EngineLogic Lab v0.1.0 — Experimental Release

## Contents

- Experimental C99 shared control core and C++17 wrapper.
- Static web demonstration using the rebuilt WebAssembly artifact.
- Native, WebAssembly contract, input-integrity and parity tests.
- Bilingual README and technical documentation.

## Validation

Local MSVC build completed and CTest passed 5/5 tests. GitHub Actions run [46277452023](https://github.com/Elitoow/enginelogic-lab/actions/runs/46277452023) passed both Windows native and Linux GCC/WASM jobs, including WASM rebuild, 60-vector numeric checks, parity, and static candidate audit. GitHub Pages deployment run [46277597457](https://github.com/Elitoow/enginelogic-lab/actions/runs/46277597457) succeeded. The live web UI was exercised for ignition, start, accelerator/load, gear/clutch, sensor fault, shutdown and restart; no browser console errors or warnings were observed. Software test results do not represent physical engine, ECU, vehicle, dynamometer, safety, or performance validation.

## Explicit exclusions and limits

The Windows desktop experiment and sample calibration are absent. No actual ECU or vehicle integration, hardware I/O, production firmware, or validated engine model is included. The browser plant is a simplified JavaScript model.

This software is an experimental simulator, not an ECU or automotive firmware. See `docs/KNOWN_LIMITATIONS.md`.
