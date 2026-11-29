# Static deployment notes

Serve the contents of `dist/` as a static site over HTTP(S). This candidate uses relative references and includes `favicon.svg`, CSS, JavaScript, and the rebuilt WebAssembly module. No backend, database, cookies, or external runtime requests are required by the inspected app.

The page fetches WASM from the same directory. Configure the static host to serve `.wasm` with `application/wasm`. The exact Content Security Policy depends on the host; it must allow the local script and WebAssembly execution.

GitHub Pages uses the manual workflow documented in `../docs/GITHUB_PAGES.md`. No deployment occurs on push.
