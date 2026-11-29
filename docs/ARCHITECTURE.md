# Architecture

## Included components

- `shared-core/`: C99 ECU-output calculations, input/calibration validation, runtime diagnostics, and persistent simulation state.
- `core-cpp/`: C++17 wrapper and native test targets.
- `web-experience/src/`: small C ABI bridge exported by WebAssembly.
- `web-experience/dist/`: static browser demonstration, original SVG favicon, and rebuilt WASM. JavaScript supplies a simplified virtual engine/vehicle model; WASM calls the C99 core.
- `tests/`, `core-cpp/tests/`, `web-experience/tests/`: native, contract, invalid-input, recovery, and parity tests.
- `scripts/`: static candidate audit, static web validation, and PowerShell WASM build helper.

The PowerShell desktop experiment and the unverified default calibration file are excluded from this candidate.

## Data flow

    Browser controls -> JavaScript virtual model -> WASM bridge -> shared C99 core
    C++17 wrapper --------------------------------> shared C99 core

Five malformed raw integer boolean values in the C test matrix cannot be expressed by the C++ public `bool` API. The reported parity matrix identifies those as not applicable.

## Static web hosting

`web-experience/dist/index.html` uses relative CSS, JavaScript, favicon, and WASM paths. Browser WASM fetch requires an HTTP(S) origin; no application backend or remote runtime dependency is used. GitHub Pages can serve this directory with the manual workflow under `.github/workflows/pages.yml`.

## Build graph

CMake builds the shared C99 core, C++17 wrapper, native tests, and native bridge contract tests. Clang/LLD builds the no-import WebAssembly module from the same C99 source and the web bridge. The WASM is rebuilt from source before the release ZIP is assembled.
