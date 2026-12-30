#!/usr/bin/env bash
# Builds the example plug-ins that the documentation site runs, and then the site:
#   scripts/site.sh                              serves it on http://localhost:8080
#   scripts/site.sh --out DIR --base /PATH       writes it to DIR, for a server that has it at /PATH
set -euo pipefail
cd "$(dirname "$0")/.."

mkdir -p site/plugins
for name in greet count loud; do
  blood build "$name.$name" --target wasm32-unknown-unknown --emit cdylib -o "site/plugins/$name.wasm"
done

args=()
while [ $# -gt 0 ]; do
  # The site program runs in site/, so make the path of the output absolute.
  if [ "$1" = --out ] && [ $# -gt 1 ]; then
    mkdir -p "$2"
    args+=(--out "$(cd "$2" && pwd)")
    shift 2
  else
    args+=("$1")
    shift
  fi
done
cd site
exec blood run -- ${args[@]+"${args[@]}"}
