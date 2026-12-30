#!/usr/bin/env bash
# Builds the example plug-in with and without SIMD, and calls it in two Extism hosts:
#   - the Extism CLI, which uses wazero. Set EXTISM if it is not on PATH.
#   - host.c over libextism, which uses Wasmtime. Set LIBEXTISM to the directory that has
#     extism.h and the library. Without it, this host is skipped, but not in CI.
set -euo pipefail
cd "$(dirname "$0")/.."

extism=${EXTISM:-extism}
libextism=${LIBEXTISM:-}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

fail() {
  echo "FAIL ($mode): $1" >&2
  cat "$work/out" "$work/err" >&2
  exit 1
}

# Calls greet in the CLI with the input $1 and more options. Keeps the exit status in $status.
call_cli() {
  status=0
  "$extism" call "$work/greet.wasm" greet --input "$1" --log-level info "${@:2}" \
    >"$work/out" 2>"$work/err" || status=$?
}

# Calls greet two times in host.c with the input $1, and the config $2 if there is one.
call_host() {
  LD_LIBRARY_PATH="$libextism" DYLD_LIBRARY_PATH="$libextism" \
    "$work/host" "$work/greet.wasm" greet "$@" >"$work/out" 2>"$work/err" ||
    fail "host.c did not run the plug-in"
}

if [ -n "$libextism" ]; then
  "${BLOOD_CC:-cc}" -Wall -Wextra -Werror -I"$libextism" scripts/host.c \
    -L"$libextism" -lextism -o "$work/host"
elif [ -n "${CI:-}" ]; then
  echo "FAIL: LIBEXTISM is not set" >&2
  exit 1
else
  echo "skipped: LIBEXTISM is not set, so there is no test in Wasmtime"
fi

for mode in simd no-simd; do
  flags=
  if [ "$mode" = no-simd ]; then flags=-mno-simd128; fi
  BLOOD_CPU=$flags blood build greet.greet --target wasm32-unknown-unknown --emit cdylib \
    -o "$work/greet.wasm"

  call_cli '{"name":"Ada"}'
  [ "$status" -eq 0 ] || fail "the call returned $status"
  [ "$(cat "$work/out")" = '{"greeting":"Hello, Ada!"}' ] || fail "the output is wrong"
  grep -q 'greeting Ada' "$work/err" || fail "the log message is missing"

  call_cli '{"name":"Ada"}' --config 'greeting=Good morning'
  [ "$(cat "$work/out")" = '{"greeting":"Good morning, Ada!"}' ] || fail "the config is not used"

  call_cli '{}'
  [ "$status" -ne 0 ] || fail "input that is not a request did not fail"
  grep -q 'the input is not valid' "$work/err" || fail "the error message is missing"
  echo "ok: $mode, Extism CLI"

  [ -n "$libextism" ] || continue
  call_host '{"name":"Ada"}'
  [ "$(grep -cxF 'ok {"greeting":"Hello, Ada!"}' "$work/out")" -eq 2 ] ||
    fail "the output in host.c is wrong"
  call_host '{"name":"Ada"}' '{"greeting":"Good morning"}'
  [ "$(grep -cxF 'ok {"greeting":"Good morning, Ada!"}' "$work/out")" -eq 2 ] ||
    fail "the config in host.c is not used"
  call_host '{}'
  [ "$(grep -c '^error the input is not valid' "$work/out")" -eq 2 ] ||
    fail "the error in host.c is wrong"
  echo "ok: $mode, libextism"
done
