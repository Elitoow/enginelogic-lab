#!/usr/bin/env bash
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/.." && pwd)"
clang --target=wasm32 -std=c99 -O2 -nostdlib \
  -I"$ROOT/shared-core/include" \
  "$ROOT/shared-core/src/pavi_ecu_shared_core.c" \
  "$HERE/src/pavi_ecu_experience_wasm.c" \
  -Wl,--no-entry \
  -Wl,--strip-all \
  -Wl,--export-memory \
  -Wl,--initial-memory=131072 \
  -Wl,--max-memory=131072 \
  -o "$HERE/dist/pavi_ecu_experience.wasm"
echo "WASM built: $HERE/dist/pavi_ecu_experience.wasm"
