# extism-blood-pdk

Write [Extism](https://extism.org) plug-ins in [Blood](https://github.com/anomalyco/blood).

> [!WARNING]
> This package is experimental, and Blood is pre-alpha. The package is pinned to Blood 0.0.27.
> A later Blood release can break it.

This is a community project. It is not an official Extism or Blood package.

## Example

```blood
fn run() -> i32 needs { extism_pdk.Host } {
    let name = extism_pdk.input_text() catch { std.Malformed { .. } => {
        return extism_pdk.fail_with("the input is not UTF-8")
    } }
    extism_pdk.Host.log(.Info, "greeting $name")
    extism_pdk.output_text("Hello, $name!")
    0
}

@export("greet")
pub fn greet() -> i32 { provide { extism_pdk.Live } { run() } }
```

[`examples/greet`](examples/greet) is a complete plug-in with JSON input and output, and tests.

## Add the package

There is no tagged release yet, so use a full commit SHA:

```sh
blood pkg add github:Eleven19/extism-blood-pdk@COMMIT_SHA --name extism_pdk --allow-ffi
```

`--allow-ffi` is necessary because the package contains a small C file, [`shim.c`](shim.c).
Extism requires that a plug-in import its functions from the module `extism:host/env`. We found
no way to name an import module in Blood 0.0.27, so the C file does it.

## Build and run a plug-in

You need `clang` with the `wasm32` target and `wasm-ld`, both from the same LLVM version. Apple's
`clang` does not have this target. With Homebrew:

```sh
brew install llvm@22 lld@22
export BLOOD_CC="$(brew --prefix llvm@22)/bin/clang"
export BLOOD_WASM_LD="$(brew --prefix lld@22)/bin/wasm-ld"

blood build greet.greet --target wasm32-unknown-unknown --emit cdylib -o greet.wasm
extism call greet.wasm greet --input '{"name":"Ada"}' --log-level info
```

The modules use WebAssembly SIMD. For a host without SIMD, set `BLOOD_CPU=-mno-simd128` when you
build.

## Test a plug-in

`Host.Capture` replaces the Extism host, so `blood test` runs your plug-in as native code:

```blood
test "greets by name" {
    provide { extism_pdk.Host.Capture("Ada") } {
        assert run() == 0
        assert extism_pdk.Captured.output_text()? == "Hello, Ada!"
    }
}
```

## What it supports

| Extism feature | Supported |
| --- | --- |
| Input, output and errors | Yes |
| Logging | Yes |
| Config, variables and HTTP | Not yet |
| Host functions of your own | Not yet |

## Develop

```sh
blood check && blood lint && blood test
```

## License

[Apache-2.0](LICENSE)
