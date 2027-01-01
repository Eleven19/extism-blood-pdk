# Build and run

A plug-in is a WebAssembly module. Blood compiles it with `clang`, and links it with `wasm-ld`.

## Install LLVM

`clang` and `wasm-ld` must come from the same LLVM version, and `clang` must have the `wasm32` target. Apple's tools do
not include `wasm-ld`. To see the targets of a `clang`, run `clang --print-targets`.

On macOS, with Homebrew:

```sh
brew install llvm@22 lld@22
export BLOOD_CC="$(brew --prefix llvm@22)/bin/clang"
export BLOOD_WASM_LD="$(brew --prefix lld@22)/bin/wasm-ld"
```

On Ubuntu 26.04:

```sh
sudo apt install clang-22 lld-22
export BLOOD_CC=/usr/bin/clang-22 BLOOD_WASM_LD=/usr/bin/wasm-ld-22
```

On Windows x86-64, in PowerShell:

```powershell
winget install LLVM.LLVM --version 22.1.8
$env:BLOOD_CC = "C:\Program Files\LLVM\bin\clang.exe"
$env:BLOOD_WASM_LD = "C:\Program Files\LLVM\bin\wasm-ld.exe"
```

## Build on Windows

The `blood` and `extism` commands in these guides are the same in PowerShell. Blood calls its Windows version
experimental. These are the differences:

- **Visual Studio Build Tools.** `blood test` makes a Windows program, so Blood also needs the C++ desktop workload
  and a Windows SDK. The `clang` of Visual Studio cannot make WebAssembly, so LLVM is also necessary.
- **Environment variables.** PowerShell sets a variable with its own command. For example, write
  `$env:BLOOD_CPU = "-mno-simd128"` before `blood build`. To remove it, use `Remove-Item Env:BLOOD_CPU`.
- **JSON as input.** Use PowerShell 7.3 or later. Windows PowerShell 5.1 removes the double quotes from
  `--input '{"name":"Ada"}'`.
- **Windows on arm64.** Blood has no version for it. The x86-64 version works there, but Windows must emulate it. Give
  `-Arch x64` to Blood's `install.ps1`.

## Build the module

```sh
blood build greet.greet --target wasm32-unknown-unknown --emit cdylib -o greet.wasm
```

`greet.greet` is the namespace and the function. `greet.wasm` is ready to use, and needs no other file.

## Call it from the Extism CLI

```sh
extism call greet.wasm greet --input Ada --log-level info
```

These options give a plug-in what it asks for:

| Option | What it does |
| --- | --- |
| `--config greeting=Hey` | Sets a [config](config.md) value. |
| `--allow-host example.com` | Lets the plug-in send [HTTP requests](http.md) to this server. |
| `--enable-http-response-headers` | Lets the plug-in read the headers of an HTTP answer. |
| `--log-level info` | Shows [log messages](logging.md) of this level and above. |
| `--loop 3` | Calls the function three times. [Variables](vars.md) stay. |
| `--link extism:host/user=shout.wasm` | Gives the plug-in [host functions](host-functions.md) from a module. |
| `--wasi` | Turns on WASI Preview 1 for the plug-in. |
| `--allow-path data:/data` | Gives a WASI plug-in access to a host directory. |

On Linux x86-64, use version 1.6.2 of the CLI. The 1.6.3 program
[crashes at the start](https://github.com/extism/cli/issues/115).

If you set `--memory-max`, also set `--http-response-max`. If you do not, the CLI refuses the answer to each HTTP
request.

## WASI

By default, build with `--target wasm32-unknown-unknown`. Those modules import only `extism:host/env`, so they run on
every Extism host, including hosts that have WASI turned off.

An Extism host can also enable WASI Preview 1 (`--wasi` in the Extism CLI, `with_wasi = true` in `libextism`, or
`useWasi: true` in the JavaScript SDK) and map host directories (`--allow-path` or `allowed_paths`).

Blood 0.0.30 implements only `std.sys.Stdio` natively on `--target wasm32-wasip1` (upstream issue
[anomalyco/blood#12193](https://github.com/anomalyco/blood/issues/12193)). Until Blood adds native WASI support for the
other services, this package provides opt-in WASI Preview 1 polyfill layers:

| Need | WASI layer in this package | Native test stand-in |
| --- | --- | --- |
| `std.sys.Clock` | [`WasiClock`](reference.md#wasiclock) | `std.sys.Clock.Fixed` or `Clock.Test` |
| `std.sys.Random` | [`WasiRandom`](reference.md#wasirandom) | `std.sys.Random.Fixed` |
| `std.sys.Env` | [`WasiEnv`](reference.md#wasienv) | `std.sys.Env.Empty` or `Env.Fixed` |
| [`WasiFs`](reference.md#wasifs) (preopened dirs) | [`WasiFs.Wasi`](reference.md#wasifswasi) | [`WasiFs.Memory`](reference.md#wasifsmemory) |

Provide [`Wasi`](reference.md#wasi) alongside [`Live`](reference.md#live) in your exported function:

```blood examples/wasi/wasi_demo.blood#stamp
```

- `Wasi` is not part of `Live`. A plug-in that does not provide `Wasi` imports nothing from `wasi_snapshot_preview1`,
  and `wasm-ld` strips every WASI function that your plug-in does not call.
- To also use `std.sys.Stdio`, build with `--target wasm32-wasip1 --emit cdylib` and run the host with `--wasi`.
- On Windows, the Extism CLI splits `--allow-path HOST:GUEST` on `:`, so an absolute path such as `C:\data:/data` fails.
  Use a relative host path (for example `--allow-path data:/data`), or put `allowed_paths` in a JSON manifest.

See [`examples/wasi`](examples.md#wasi) for a complete plug-in with native tests.

## Call it from your program

The module is an ordinary Extism plug-in. Any [Extism host SDK](https://extism.org/docs/concepts/host-sdk) can load it.
The tests of this package run it in two hosts: the Extism CLI, which uses wazero, and `libextism`, which uses Wasmtime.

## Hosts without SIMD

The modules use WebAssembly SIMD. For a host that does not have it, build with this variable:

```sh
BLOOD_CPU=-mno-simd128 blood build greet.greet --target wasm32-unknown-unknown --emit cdylib -o greet.wasm
```

## Deep recursion

A plug-in that recurses deeply can use all of its stack. The call then stops with a WebAssembly error. There are two
limits, and it can be necessary to increase both.

### The stack in the module

The default is 1 MiB. To set 8 MiB, add this option to `blood build`:

```sh
--wasm-stack-size 8388608
```

### The stack of the host

A host that uses Wasmtime, such as the Extism Rust SDK, has a default limit of 512 KiB. Only the host can change it:

```rust
let mut config = wasmtime::Config::new();
config.max_wasm_stack(8 << 20);
config.async_stack_size(9 << 20); // must not be less than max_wasm_stack
let plugin = extism::PluginBuilder::new(manifest).with_wasmtime_config(config).build()?;
```

Use the same `wasmtime` version as the `extism` crate. The thread that calls the plug-in must also have a sufficiently
large stack.

The Extism CLI does not use Wasmtime. Thus a plug-in can pass there and fail in a Rust host.
