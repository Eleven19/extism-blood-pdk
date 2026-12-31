# Start a plug-in

This guide makes a plug-in with one function, `greet`. It takes a name and returns a greeting.

You need [Blood](https://github.com/anomalyco/blood) 0.0.28, LLVM 22 with `clang` and `wasm-ld`, and the
[Extism CLI](https://github.com/extism/cli). [Build and run](build.md) tells you how to install LLVM.

## Make the package

A plug-in is a Blood library. Make one, and add this package to it:

```sh
blood new greet --lib
cd greet
blood pkg add github:Eleven19/extism-blood-pdk@v{version} --name extism_pdk --allow-ffi
```

`--allow-ffi` is necessary because the package has a small C file. [How it works](how-it-works.md#why-there-is-a-c-file)
tells you why.

## Name the function that you export

Blood must know the names that the plug-in exports. Add the `ffi` line to `package.blood`:

```blood
Package {
    name: "greet"
    version: "0.1.0"
    ffi: Ffi { symbols: ["greet"] }
    deps: [Dep { name: "extism_pdk", source: .Git { url: "https://github.com/Eleven19/extism-blood-pdk.git", tag: "v{version}" }, allow_ffi: true }]
}
```

## Write the function

Replace the content of `lib.blood` with `namespace greet` and this code:

```blood docs/snippets/start.blood#Refusal,greeting,run
```

```blood docs/snippets/exports.blood#greet
```

There are three functions, and each has one task:

- `greeting` does the work. It does not know about Extism input or output.
- `run` connects it to the host. [`run_text`](reference.md#run_text) reads the input, writes the output and returns
  the exit code. If `greeting` fails, the host gets `Refusal.NoName` as the error message.
- `greet` is what the host calls. It provides [`Live`](reference.md#live), the real host.

This division lets a test call `run` with a host in memory.

## Test it

Put this in `lib_tests.blood`, below `namespace greet`:

```blood docs/snippets/start_tests.blood#greets by name,refuses an empty name
```

Then run the tests:

```sh
blood test
```

## Build it and call it

```sh
blood build greet.greet --target wasm32-unknown-unknown --emit cdylib -o greet.wasm
extism call greet.wasm greet --input Ada --log-level info
```

The CLI shows the log message and then the output, `Hello, Ada!`.

## What to read next

If the words `needs`, `fails` and `provide` are new to you, read [The Blood you need](blood.md). To take JSON and not
text, read [Input, output and errors](functions.md).
