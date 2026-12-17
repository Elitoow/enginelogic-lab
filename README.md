# EngineLogic Lab

![EngineLogic Lab WebAssembly ECU Telemetry](docs/enginelogic-preview.png)

**Engine-control logic and virtual ECU simulation.** EngineLogic Lab is a recovered experimental prototype. This release candidate contains a shared C99 control core, a C++17 wrapper, a static browser demonstration, and automated numerical tests.

> Software experiment only. It is not ECU hardware, production firmware, an automotive control device, or a validated engine model. It has not been validated on a vehicle, real ECU, or dynamometer.

## Included

- C99 shared core with input/calibration validation, fuel and ignition map lookup, output calculations, runtime diagnostics, and deterministic failure handling.
- C++17 API wrapper.
- Browser demonstration using the compiled WebAssembly core for ECU output calculations. JavaScript provides a simplified virtual engine/vehicle model and interface.
- C/C++ tests, 60 numerical input vectors, WebAssembly contract/regression tests, and parity comparison tools.
- A manually triggered GitHub Pages workflow. It never deploys on push or pull request.

**Live browser demo:** [EngineLogic Lab on GitHub Pages](https://elitoow.github.io/enginelogic-lab/). The site was deployed from the reviewed candidate and exercised in a browser. GitHub Actions passed the Windows native and Linux GCC/WASM jobs; see the [CI run](https://github.com/Elitoow/enginelogic-lab/actions/runs/46277452023).

The Windows desktop experiment and its sample calibration are intentionally omitted from this first candidate: the desktop UI was not visually validated, and the calibration provenance was not established. They remain in the private archive.

## Run the browser demo

From the repository root, start any static HTTP server:

    python -m http.server 8000 --directory web-experience/dist

Open `http://127.0.0.1:8000/`. The app uses relative local assets and requires no backend. Opening the page through `file://` is unsupported because browser WebAssembly fetches require HTTP(S). If the WASM file fails to load, the page displays an error; it has no historical-binary fallback.

## Build and test the native core

Requirements: CMake 3.20+ and a C99/C++17 compiler.

    cmake -S core-cpp -B build
    cmake --build build --config Debug
    ctest --test-dir build -C Debug --output-on-failure

For a single-configuration generator, configure with `-DCMAKE_BUILD_TYPE=Debug` and run CTest without `-C Debug`.

## Rebuild and test WebAssembly

Requirements: Clang/LLVM with `wasm-ld` and Node.js 22+. Emscripten and npm packages are not required.

On Linux/macOS with Bash:

    bash web-experience/build_wasm.sh

On Windows PowerShell 7, ensure `clang.exe` is on `PATH`, then run:

    pwsh -NoProfile -File .\scripts\build-wasm.ps1

Run the WebAssembly checks and parity comparison using the CI workflow or the commands in `.github/workflows/ci.yml`. The included WASM was rebuilt from the included C99 core and bridge. It has fixed 128 KiB linear memory and no imports.

## Reported numerical comparison

The reviewed test matrix compared 60 vectors across C99 and real WebAssembly over 18 output/state fields at absolute tolerance `1e-5`; all 60 passed, with maximum observed delta approximately `3.71e-8`. C99 and C++17 passed 55 comparable vectors over 18 fields. Five raw invalid-boolean cases cannot be represented by the C++ `bool` API and are reported as not applicable. This is evidence for those vectors only, not exhaustive validation.

## Architecture

    Browser controls -> JavaScript virtual plant -> WASM bridge -> shared C99 core
    C++17 wrapper -------------------------------> shared C99 core

See `docs/ARCHITECTURE.md`, `docs/NUMERIC_INPUT_CONTRACT.md`, and `docs/TELEMETRY_PROTOCOL_V1.md`.

## Limitations

- Simplified software model; no full engine or vehicle physics validation.
- No real ECU protocol, hardware I/O, vehicle integration, engine bench, or dynamometer validation.
- Core parity applies to the 60 documented vectors; it does not establish hardware compatibility or automotive safety.
- The C++ wrapper cannot express five malformed raw-integer boolean inputs supported by the C interface.
- `INVALID_OUTPUT` was not reproduced with valid test vectors.
- The Windows desktop app is not included in this release and remains unvalidated.
- GitHub-hosted CI and Pages deployment have passed for the reviewed candidate. Pages deployment is manual; the currently deployed site is available at the link above.
- The included project material is licensed under MIT. GitHub Actions used by CI/Pages are external and remain under their upstream terms.

## Identity and development transparency

Historical name: PAVI ECU Lab PC1 / HF6. Public name: EngineLogic Lab. Current identity: Elito Pavi / Beyond Systems.

EngineLogic Lab was developed under the direction of its creator, with extensive AI-assisted programming using OpenAI Codex. This statement reflects the owner’s account. The recovered core, wrapper, tests, browser assets, and WASM match the E.01 candidate byte for byte and originate from the recovered D.02 candidate. Their historical snapshots have no surviving Git authorship, per-file copyright headers, or license metadata; the precise human/AI contribution and any third-party inputs cannot be independently mapped line by line. Release documentation, packaging and validation scripts, workflows, and the new favicon were also prepared with AI assistance. The calibration and desktop files whose redistribution was not cleared remain excluded.

## Project History

- **Public release:** repository created 2026-11-29.
- **Lineage:** Derived from earlier private snapshots (PAVI ECU Lab PC1 and HF1-HF6, ZIP packages with checksums, no Git history). The original dates of those snapshots are not verified.
- **Last verified push:** 2026-12-16. Status: experimental.
- **Development and AI assistance:** Most code was generated with AI coding assistants (including Codex, ChatGPT and Claude) under the owner's direction; some parts were written by the owner. Line-by-line authorship is not claimed. Owner's contribution: requirements, technical direction, domain knowledge, testing, quality evaluation, integration and decisions.
- **Limits:** Experimental; limitations and negative results are kept in the docs.

## License

This project is licensed under the MIT License. See `LICENSE`. Third-party GitHub Actions referenced by the workflows remain subject to their respective upstream terms.
