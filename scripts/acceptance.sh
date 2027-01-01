#!/usr/bin/env bash
# Builds the example plug-ins with and without SIMD, and calls them in two Extism hosts:
#   - the Extism CLI, which uses wazero. Set EXTISM if it is not on PATH.
#   - host.c over libextism, which uses Wasmtime. Set LIBEXTISM to the directory that has
#     extism.h and the library. Without it, this host is skipped, but not in CI.
set -euo pipefail
cd "$(dirname "$0")/.."

extism=${EXTISM:-extism}
libextism=${LIBEXTISM:-}
# Git Bash has -W, which gives a path that Windows programs can read.
work=$(cd "$(mktemp -d)" && { pwd -W 2>/dev/null || pwd; })
server=
trap cleanup EXIT

cleanup() {
  if [ -n "$server" ]; then
    kill "$server"
    wait "$server" 2>/dev/null || true
  fi
  rm -rf "$work"
}

fail() {
  echo "FAIL ($mode): $1" >&2
  cat "$work/out" "$work/err" >&2
  exit 1
}

# Builds the example $1.
build() {
  BLOOD_CPU=$flags blood build "$1.$1" --target wasm32-unknown-unknown --emit cdylib \
    -o "$work/$1.wasm"
}

# Calls the example $1 in the CLI with the input $2 and more options. Keeps the exit status in
# $status.
call_cli() {
  status=0
  "$extism" call "$work/$1.wasm" "$1" --input "$2" --log-level info "${@:3}" \
    >"$work/out" 2>"$work/err" || status=$?
}

# Calls the example $1 two times in host.c with the input $2, and the config $3 if there is one.
# Uses the manifest of the example, if there is one.
call_host() {
  local plugin="$work/$1.wasm"
  if [ -f "$work/$1.json" ]; then plugin="$work/$1.json"; fi
  LD_LIBRARY_PATH="$libextism" DYLD_LIBRARY_PATH="$libextism" \
    "$work/host" "$plugin" "$@" >"$work/out" 2>"$work/err" ||
    fail "host.c did not run the plug-in"
}

if [ -n "$libextism" ]; then
  library=extism
  if [ -f "$libextism/extism.dll" ]; then
    # On Windows, extism.lib is the static library, and extism.dll.lib is for the DLL. Windows looks
    # for the DLL in the directory of the program.
    library=extism.dll
    cp "$libextism/extism.dll" "$work"
  fi
  "${BLOOD_CC:-cc}" -Wall -Wextra -Werror -I"$libextism" scripts/host.c \
    -L"$libextism" "-l$library" -o "$work/host"
elif [ -n "${CI:-}" ]; then
  echo "FAIL: LIBEXTISM is not set" >&2
  exit 1
else
  echo "skipped: LIBEXTISM is not set, so there is no test in Wasmtime"
fi

# The CLI gets the host function `shout` from a second module. host.c has its own.
"${BLOOD_CC:-clang}" --target=wasm32 -O2 -Wall -Wextra -Werror -c scripts/shout.c \
  -o "$work/shout.o"
"${BLOOD_WASM_LD:-wasm-ld}" --no-entry "$work/shout.o" -o "$work/shout.wasm"

# The example `relay` sends its requests to this server.
python3 scripts/server.py >"$work/port" &
server=$!
for _ in $(seq 50); do
  if [ -s "$work/port" ]; then break; fi
  sleep 0.1
done
[ -s "$work/port" ] || { echo "FAIL: the HTTP server did not start" >&2; exit 1; }
url="http://127.0.0.1:$(cat "$work/port")"
echo "{\"wasm\":[{\"path\":\"$work/relay.wasm\"}],\"allowed_hosts\":[\"127.0.0.1\"]}" >"$work/relay.json"

for mode in simd no-simd; do
  flags=
  if [ "$mode" = no-simd ]; then flags=-mno-simd128; fi
  build greet
  build count
  build loud
  build relay
  BLOOD_CPU=$flags blood build wasi_demo.stamp --target wasm32-unknown-unknown --emit cdylib \
    -o "$work/wasi_demo.wasm"
  BLOOD_CPU=$flags blood build greet.greet --target wasm32-wasip1 --emit cdylib \
    -o "$work/greet_wasi.wasm"

  call_cli greet '{"name":"Ada"}'
  [ "$status" -eq 0 ] || fail "the call returned $status"
  [ "$(cat "$work/out")" = '{"greeting":"Hello, Ada!"}' ] || fail "the output is wrong"
  grep -q 'greeting Ada' "$work/err" || fail "the log message is missing"

  call_cli greet '{"name":"Ada"}' --config 'greeting=Good morning'
  [ "$(cat "$work/out")" = '{"greeting":"Good morning, Ada!"}' ] || fail "the config is not used"

  call_cli greet '{}'
  [ "$status" -ne 0 ] || fail "input that is not a request did not fail"
  grep -q 'the input is not valid' "$work/err" || fail "the error message is missing"

  # Variables keep their values between the calls.
  call_cli count '' --loop 3
  [ "$(tr -s '\n' ' ' <"$work/out")" = '1 2 3 ' ] || fail "the variables are not kept"

  call_cli loud 'hello' --link "extism:host/user=$work/shout.wasm"
  [ "$(cat "$work/out")" = 'HELLO!' ] || fail "the host function is not used"

  call_cli relay 'hello' --allow-host 127.0.0.1 --enable-http-response-headers \
    --config "url=$url/echo"
  [ "$(cat "$work/out")" = 'hello' ] || fail "the answer of the server is wrong"
  grep -q 'the answer is text/plain' "$work/err" || fail "a header is missing"
  call_cli relay 'hello' --allow-host 127.0.0.1 --config "url=$url/missing"
  grep -q 'Problem.Status { code: 404 }' "$work/err" || fail "the HTTP status is wrong"
  call_cli relay 'hello' --config "url=$url/echo"
  grep -q 'is not allowed' "$work/err" || fail "the host did not refuse the request"

  # WASI polyfill example: clock, random, env and preopened directory file I/O.
  rm -rf "$work/wasi_data"
  mkdir -p "$work/wasi_data"
  printf 'seed42' >"$work/wasi_data/seed.txt"
  status=0
  (cd "$work" && "$extism" call wasi_demo.wasm stamp --input 'hello-world' --wasi \
    --allow-path 'wasi_data:/data') >"$work/out" 2>"$work/err" || status=$?
  [ "$status" -eq 0 ] || fail "wasi_demo returned $status"
  grep -q '"seed":"seed42"' "$work/out" || fail "wasi_demo did not read seed.txt"
  grep -q '"token_len":16' "$work/out" || fail "wasi_demo did not get random bytes"
  grep -q '"files":2' "$work/out" || fail "wasi_demo did not list /data"
  grep -q '^seed42:hello-world:[0-9a-f]\{16\}$' "$work/wasi_data/note.txt" ||
    fail "wasi_demo did not write note.txt"

  # wasm32-wasip1 build also runs with --wasi.
  status=0
  "$extism" call "$work/greet_wasi.wasm" greet --input '{"name":"Ada"}' --wasi \
    >"$work/out" 2>"$work/err" || status=$?
  [ "$status" -eq 0 ] || fail "greet on wasm32-wasip1 returned $status"
  [ "$(cat "$work/out")" = '{"greeting":"Hello, Ada!"}' ] ||
    fail "greet on wasm32-wasip1 output is wrong"
  echo "ok: $mode, Extism CLI"

  [ -n "$libextism" ] || continue
  call_host greet '{"name":"Ada"}'
  [ "$(grep -cxF 'ok {"greeting":"Hello, Ada!"}' "$work/out")" -eq 2 ] ||
    fail "the output in host.c is wrong"
  call_host greet '{"name":"Ada"}' '{"greeting":"Good morning"}'
  [ "$(grep -cxF 'ok {"greeting":"Good morning, Ada!"}' "$work/out")" -eq 2 ] ||
    fail "the config in host.c is not used"
  call_host greet '{}'
  [ "$(grep -c '^error the input is not valid' "$work/out")" -eq 2 ] ||
    fail "the error in host.c is wrong"

  call_host count ''
  [ "$(cat "$work/out")" = $'ok 1\nok 2' ] || fail "the variables in host.c are not kept"

  call_host loud 'hello'
  [ "$(cat "$work/out")" = $'ok HELLO!\nok HELLO!' ] ||
    fail "the host function in host.c is not used"

  call_host relay 'hello' "{\"url\":\"$url/echo\"}"
  [ "$(cat "$work/out")" = $'ok hello\nok hello' ] || fail "the answer in host.c is wrong"
  call_host relay 'hello' "{\"url\":\"$url/missing\"}"
  [ "$(grep -cxF 'error Problem.Status { code: 404 }' "$work/out")" -eq 2 ] ||
    fail "the HTTP status in host.c is wrong"
  echo "ok: $mode, libextism"
done
