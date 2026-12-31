# Host functions

A host can give a plug-in functions that are not part of Extism: to read its database, or to draw on its screen. This
guide makes a plug-in, [`loud`](examples.md#loud), that calls one of them. The function is `shout`. It takes text, and
returns it in capital letters.

Here, `shout` is a JavaScript function in this page:

```demo
loud
```

## Import the function

An Extism plug-in imports these functions from the module `extism:host/user`. Blood 0.0.28 cannot name the module of an
import, so your plug-in needs a small C file. You do not have to write C: copy this file, and change its last line.

```c examples/loud/imports.c
```

Write one `HOST_FN` line for each function, with the result, the name, the parameters and the arguments:

```c
HOST_FN(uint64_t, shout, (uint64_t text), (text))
HOST_FN(void, remember, (uint64_t key, uint64_t value), (key, value))
HOST_FN(uint64_t, workspace, (void), ())
```

Add the file and its functions to `package.blood`:

```blood
ffi: Ffi { symbols: ["loud", "host_*"], common: Link { c_sources: ["imports.c"] } }
```

Then declare the functions in Blood. The C file puts `host_` before each name:

```blood examples/loud/loud.blood#Imports
```

## Make a service

Do not call `Imports.shout` from your plug-in code. Make a service, and give it a layer that calls the host. Then a test
can use a different layer.

```blood examples/loud/loud.blood#Voice,Voice.Extism
```

Extism passes text and bytes as the offset of a block in the host's memory:

```diagram
host-fn-roundtrip
```

1. [`store_text`](reference.md#store_text) copies your text into a new block.
2. The host reads the block, and returns the offset of its own block.
3. [`take_text`](reference.md#take_text) copies the answer, and frees the block of the host.
4. [`free_block`](reference.md#free_block) frees your block. `defer` does it at the end of the function.

For bytes, use [`store_block`](reference.md#store_block) and [`take_block`](reference.md#take_block). A number needs no
block.

## Use the service

The plug-in needs `Voice`, as it needs `Host`:

```blood examples/loud/loud.blood#run,loud
```

## Test it

```blood examples/loud/loud_tests.blood
```

## Run it

Each Extism host SDK has a way to add functions. Use the module name `extism:host/user`.
For JavaScript, see [Run in a browser](browser.md#add-host-functions).

The Extism CLI can take the functions from a second module. The C file `scripts/shout.c` makes one, with `shout`:

```sh
"$BLOOD_CC" --target=wasm32 -O2 -c scripts/shout.c -o shout.o
"$BLOOD_WASM_LD" --no-entry shout.o -o shout.wasm
extism call loud.wasm loud --input hello --link extism:host/user=shout.wasm
```

[`scripts/shout.c`](https://github.com/Eleven19/extism-blood-pdk/blob/main/scripts/shout.c) is in the repository.
