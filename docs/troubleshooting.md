# Troubleshooting

Find the text of the message, and do what it tells you.

## Build errors

### must declare the `ffi` it writes

The plug-in exports a function, and `package.blood` does not name it. Add the `ffi` line, with each exported name:

```blood
ffi: Ffi { symbols: ["greet"] }
```

### cannot provide `extism_pdk.Kernel`

This has the same cause. It can also mean that the `Dep` of `extism_pdk` does not have `allow_ffi: true`.

### unsupported closure

Blood 0.0.30 does not let a function without a name use the services of its layer. Move the code to an ordinary function,
or do the work without the inner function. In a layer that calls the host, use
[`store_text`, `take_text` and `defer`](host-functions.md#make-a-service).

### No available targets are compatible with triple "wasm32"

Your `clang` does not have the `wasm32` target. Set `BLOOD_CC` to one that has it. See [Install LLVM](build.md#install-llvm).

### unable to access 'NUL'

Some versions of Git for Windows [have this problem](https://github.com/anomalyco/blood/issues/13129), and Blood cannot
get the package. Update Git to version 2.56.1 or later.

### No Windows ARM64 archive is published

Blood has no version for Windows on arm64. Give `-Arch x64` to `install.ps1`. See
[Build on Windows](build.md#build-on-windows).

## Errors when you call the plug-in

### unknown function

The module does not export that name. Compare the name in `@export("greet")` with the name that you call.

### the input is not valid

`run_json` could not decode the input. The rest of the message tells the position. In a shell, put JSON in single quotes.
Windows PowerShell 5.1 removes the double quotes from it, so use PowerShell 7.3 or later.

### `Refusal.NoName`, or another name from your code

Your function failed, and its failure derives `Show`. To send a message that people can read, see
[Write your own error messages](functions.md#write-your-own-error-messages).

### HTTP request to '…' is not allowed

The host does not allow this server. See [Let the plug-in send](http.md#let-the-plug-in-send).

### module[extism:host/user] not instantiated

The plug-in imports a host function, and the host does not have it. See [Run it](host-functions.md#run-it).

### response.header(..) is always .None

The host does not give the headers to plug-ins. See
[Read the headers of the answer](http.md#read-the-headers-of-the-answer).

### The Extism CLI crashes at the start

Version 1.6.3 for Linux x86-64 [has this problem](https://github.com/extism/cli/issues/115). Use version 1.6.2.

### The call stops with a stack error

The plug-in recurses more deeply than its stack or the stack of the host permits. See
[Deep recursion](build.md#deep-recursion).

### The module does not compile in the host

The host possibly does not have WebAssembly SIMD. See [Hosts without SIMD](build.md#hosts-without-simd).

## Errors in a browser

### readFile not supported in this environment

`createPlugin` got a short name. Give it a `URL`. See [Give settings to the plug-in](browser.md#give-settings-to-the-plug-in).

### cannot resolve import "extism:host/user"

The plug-in imports a host function, and the page does not have it. See [Add host functions](browser.md#add-host-functions).

### "allowedHosts" requires "runInWorker: true"

The browser does not have JavaScript Promise Integration. See [Send HTTP requests](browser.md#send-http-requests).

### Failed to fetch, Load failed, or NetworkError

The browser stopped the request, or got no answer. The console of the browser tells the cause, which is frequently CORS.
See [Send HTTP requests](browser.md#send-http-requests).

## Errors in tests

### no Extism kernel in a native build

A test provides `Live`, or a layer such as `Host.Extism`. Provide [a stand-in](test.md#the-stand-ins).
