#!/usr/bin/env bash
# Runs the code of the browser guide (docs/browser) in Extism's JavaScript SDK, on Node 24 or later.
set -euo pipefail
cd "$(dirname "$0")/.."

for name in snippets.greet count.count loud.loud relay.relay; do
  blood build "$name" --target wasm32-unknown-unknown --emit cdylib -o "docs/browser/${name#*.}.wasm"
done
cd docs/browser
npm ci --ignore-scripts --no-audit --no-fund

# The SDK sends HTTP requests with JSPI, which Node 24 has only with this flag.
flags=()
if ! node -e 'process.exit("Suspending" in WebAssembly ? 0 : 1)'; then
  flags+=(--experimental-wasm-jspi)
fi
exec node ${flags[@]+"${flags[@]}"} test.mjs
