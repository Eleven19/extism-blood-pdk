# extism-blood-pdk

Write [Extism](https://extism.org) plug-ins in [Blood](https://github.com/anomalyco/blood).

> [!WARNING]
> This package is experimental, and Blood is pre-alpha. The package is pinned to Blood 0.0.30.
> A later Blood release can break it.

This is a community project. It is not an official Extism or Blood package.

## Documentation

The documentation site has guides, an API reference and plug-ins that run in the browser. It is a Blood
program, in [`site`](site). To read it on your computer, clone this repository and run
`scripts/site.sh`, then open <http://localhost:8080>. You need the tools of
[Build and run a plug-in](#build-and-run-a-plug-in).

## Example

```blood
@derive(Copy, Show)
enum Refusal { NoName }

fn greeting(name: str) -> str needs { extism_pdk.Host } fails { Refusal } {
    if name.is_empty() { fail .NoName }
    extism_pdk.Host.log(.Info, "greeting $name")
    "Hello, $name!"
}

fn run() -> i32 needs { extism_pdk.Host } {
    extism_pdk.run_text({ name => try greeting(name) })
}

@export("greet")
pub fn greet() -> i32 { provide { extism_pdk.Live } { run() } }
```

`run_text` reads the input, writes the output and returns the exit code. If `greeting` fails, the
host gets the failure as the error message: here, `Refusal.NoName`. To write your own message,
implement `std.Show` for the error type. `run_json` does the same for types that derive
`std.Json`, and `run_bytes` for binary data.

[`examples/greet`](examples/greet) is a complete plug-in with JSON input and output, and tests.

## Start a plug-in

Make a library package, and add this package to it:

```sh
blood new greet --lib
cd greet
blood pkg add github:Eleven19/extism-blood-pdk@v0.3.1 --name extism_pdk --allow-ffi
```

`--allow-ffi` is necessary because the package contains a small C file, [`shim.c`](shim.c).
Extism requires that a plug-in import its functions from the module `extism:host/env`. We found
no way to name an import module in Blood 0.0.30, so the C file does it.

Blood also needs the names of the functions that the plug-in exports. Add the `ffi` line to
`package.blood`:

```blood
Package {
    name: "greet"
    version: "0.1.0"
    ffi: Ffi { symbols: ["greet"] }
    deps: [Dep { name: "extism_pdk", source: .Git { url: "https://github.com/Eleven19/extism-blood-pdk.git", tag: "v0.3.1" }, allow_ffi: true }]
}
```

Then write the plug-in in `lib.blood`. Put `namespace greet` before the code of the example above.

## Build and run a plug-in

You need `clang` with the `wasm32` target and `wasm-ld`, both from the same LLVM version. Apple's
tools do not include `wasm-ld`.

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

[Build on Windows](docs/build.md#build-on-windows) tells you what else is necessary there.

Then build the plug-in and call it:

```sh
blood build greet.greet --target wasm32-unknown-unknown --emit cdylib -o greet.wasm
extism call greet.wasm greet --input Ada --log-level info
```

On Linux x86-64, use Extism CLI 1.6.2. The 1.6.3 binary
[crashes at the start](https://github.com/extism/cli/issues/115).

The modules use WebAssembly SIMD. For a host without SIMD, set `BLOOD_CPU=-mno-simd128` when you
build.

### Deep recursion

A plug-in that recurses deeply can use all of its stack. The call then fails with a WebAssembly
error. There are two limits, and you can need to increase both:

- **The stack in the plug-in's memory.** The default is 1 MiB. To set 8 MiB, add
  `--wasm-stack-size 8388608` to `blood build`.
- **The stack of the host.** A host that uses Wasmtime, such as the Extism Rust SDK, has a
  default limit of 512 KiB. Only the host can change it:

  ```rust
  let mut config = wasmtime::Config::new();
  config.max_wasm_stack(8 << 20);
  config.async_stack_size(9 << 20); // must not be less than max_wasm_stack
  let plugin = extism::PluginBuilder::new(manifest).with_wasmtime_config(config).build()?;
  ```

  Use the same `wasmtime` version as the `extism` crate. The thread that calls the plug-in must
  also have a sufficiently large stack.

The Extism CLI does not use Wasmtime, so a plug-in can pass there and fail in a Rust host.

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

## Read the config

`Config` gives the settings that the host passes to the plug-in:

```blood
fn greeting(name: str) -> str needs { extism_pdk.Config } {
    let word = extism_pdk.Config.get("greeting") ?? "Hello"
    "$word, $name!"
}
```

`Live` provides it in a plug-in. In a native test, provide
`extism_pdk.Config.Fixed([("greeting", "Good morning")])`. Extism does not tell a plug-in that a
value is empty, so `get` returns `.None` for an empty value.

## Keep data between calls

`Vars` keeps data until the host unloads the plug-in:

```blood
fn visits() -> str needs { extism_pdk.Vars } fails { std.Malformed } {
    let visits = "${extism_pdk.Vars.get_text("visits")? ?? ""}*"
    extism_pdk.Vars.set_text("visits", visits)
    visits
}
```

`get_json` and `set_json` do the same for numbers and for types that derive `std.Json`, and `get`
and `set` for bytes. `remove` removes a variable. `Live` provides `Vars` in a
plug-in. In a native test, provide `extism_pdk.Vars.Memory`.

- Extism cannot keep an empty value. If you set one, it removes the variable.
- The host limits the size of all variables, to 1 MiB by default. A host can also turn variables
  off. If a value does not fit, or variables are off, `set` stops the call, and the plug-in cannot
  handle that error.

[`examples/count`](examples/count) is a complete plug-in that counts its calls.

## Send HTTP requests

`Http` asks the host to send a request:

```blood
fn page(url: str) -> str needs { extism_pdk.Http } fails { std.Malformed } {
    extism_pdk.Http.get(url).text()?
}
```

For other methods, headers or a body, use `Http.send`:

```blood
let response = extism_pdk.Http.send(extism_pdk.HttpRequest {
    url: "https://example.com/notes"
    method: "POST"
    headers: [("content-type", "text/plain")]
    body: std.bytes.of_str("Hello")
})
```

For JSON, `HttpRequest.post_json` makes the request, and `response.json` decodes the answer into a
type that derives `std.Json`:

```blood
let response = extism_pdk.Http.send(extism_pdk.HttpRequest.post_json("https://example.com/notes", note))
let saved = response.json<Note>()?
```

`Live` provides `Http` in a plug-in. In a native test, provide `Http.Fake`, which gives each
request to a function that makes the answer. The function cannot use variables from the test:

```blood
extism_pdk.Http.Fake({ move request => extism_pdk.HttpResponse { status: 200, body: request.body } })
```

- The host refuses all requests by default. It must allow each server, for example with
  `--allow-host example.com` in the Extism CLI.
- A status such as 404 is a normal answer, so examine `response.status`. If the host refuses a
  request, gets no answer, or gets an answer that is too large, it stops the call, and the plug-in
  cannot handle that error.
- `response.header("content-type")` is `.None` unless the host lets plug-ins read the headers. In
  the Extism CLI, the option is `--enable-http-response-headers`.

[`examples/relay`](examples/relay) is a complete plug-in that sends its input to a server.

## Call host functions of your own

A host can give a plug-in more functions, in the module `extism:host/user`. To call one, you need
a small C file in your plug-in, because Blood 0.0.30 cannot name the module of an import. Copy
[`examples/loud/imports.c`](examples/loud/imports.c), and write one `HOST_FN` line for each
function: the result, the name, the parameters, and the arguments.

```c
HOST_FN(uint64_t, shout, (uint64_t text), (text))
HOST_FN(void, remember, (uint64_t key, uint64_t value), (key, value))
HOST_FN(uint64_t, workspace, (void), ())
```

Add the file and its functions to `package.blood`:

```blood
ffi: Ffi { symbols: ["loud", "host_*"], common: Link { c_sources: ["imports.c"] } }
```

Then declare the functions in Blood. Each name starts with `host_`:

```blood
extern service Imports {
    fn shout(text: u64) -> u64 = "host_shout"
}

layer Voice.Extism: Voice needs { Imports, extism_pdk.Kernel } {
    fn shout(text: str) -> str {
        let block = extism_pdk.store_text(text)
        defer extism_pdk.free_block(block)
        extism_pdk.take_text(Imports.shout(block))
    }
}
```

Extism passes text and bytes as the offset of a block in the host's memory. `store_text` makes a
block, `take_text` reads and frees the block that the host returns, and `free_block` frees your own
block. For bytes, use `store_block` and `take_block`.

`Voice` is a service of the plug-in, so a native test can provide a different layer for it.
[`examples/loud`](examples/loud) is the complete plug-in, with a test. To give it `shout` in the
Extism CLI, use `--link extism:host/user=shout.wasm`, where `shout.wasm` is a module that exports
the function, such as [`scripts/shout.c`](scripts/shout.c).

## What it supports

| Extism feature | Supported |
| --- | --- |
| Input, output and errors | Yes |
| Functions with text or JSON input and output | Yes |
| Logging | Yes |
| Config | Yes |
| Variables | Yes |
| HTTP | Yes |
| Host functions of your own | Yes, with a small C file |
| WASI (clock, random, env, preopened files) | Yes, opt-in polyfill layers (`Wasi`) |

## Develop

```sh
blood check && blood lint && blood test
scripts/acceptance.sh
```

`acceptance.sh` builds the example plug-ins and calls them in the Extism CLI. If you set
`LIBEXTISM` to a directory with an unpacked
[libextism release](https://github.com/extism/extism/releases), it also calls the plug-ins from a
small C host, which uses Wasmtime. The script needs Python 3, for a local HTTP server.

### The documentation site

The text is in [`docs`](docs), and the program that makes the site is in [`site`](site):

```sh
scripts/site.sh                    # serves the site on http://localhost:8080
scripts/site.sh --out build        # writes it as static files
node scripts/host_test.mjs         # runs the plug-ins in the host of the site
scripts/browser_test.sh            # runs the code of the browser guide in Extism's JavaScript SDK
cd site && blood check && blood lint && blood test
```

- To add a page, write `docs/NAME.md`, and add it to `sections` in [`site/pages.blood`](site/pages.blood).
- A code block can take its code from a file, so that the tests compile it. Start the block with
  ```` ```blood docs/snippets/services.blood#best ````, and leave it empty. After `#` are the names of the
  functions, types or tests, with a comma between them.
- The API reference comes from the `///` comments of the package.
- A `diagram` block puts an inline SVG diagram from [`site/diagrams.blood`](site/diagrams.blood) into
  the page, and uses its text summary in Markdown exports.
- The build writes `llms.txt`, `llms-full.txt`, and a `<slug>.md` file for each page, so AI agents
  can read the documentation as plain Markdown.
- The build stops if a link goes to a page or a heading that does not exist.

On Windows, run the scripts in Git Bash.

CI runs all these commands on Linux x86-64, macOS arm64 and Windows x86-64. A pull request can merge when
the check `ci-ok` passes, and that check needs only Linux. On `main`, CI also puts the site on GitHub Pages.

## License

[Apache-2.0](LICENSE)
