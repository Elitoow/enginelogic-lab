# EngineLogic Lab — browser experiment

The browser application is a software-only demonstration. Its WebAssembly module calls the included shared C99 core for ECU-output calculations. JavaScript provides a simplified virtual engine/vehicle model, UI, and telemetry event. Nothing here is ECU hardware, vehicle firmware, or physical engine validation.

## Run locally

From the repository root:

    python -m http.server 8000 --directory web-experience/dist

Open `http://127.0.0.1:8000/`. Do not open through `file://`; WASM is fetched over HTTP(S). The site uses relative HTML, CSS, JavaScript, favicon, and WASM references.

The page emits a `pavi-ecu-telemetry` browser event for the demo UI. No real vehicle or sound-engine integration is included.
