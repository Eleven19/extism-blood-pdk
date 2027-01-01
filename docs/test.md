# Test a plug-in

You do not need WebAssembly to test a plug-in. `blood test` compiles it as native code, and the test provides a host in
memory.

```diagram
native-vs-wasm
```

## Give input, and read the answer

[`Host.Capture`](reference.md#hostcapture) is a host that passes one input to the plug-in and keeps what it answers.
[`Captured`](reference.md#captured) reads the answer:

```blood docs/snippets/start_tests.blood#greets by name
```

A failure sets the exit code and the error message:

```blood docs/snippets/start_tests.blood#refuses an empty name
```

## Test without input

If a function does not read input, call it directly. Provide only what it needs:

```blood docs/snippets/services_tests.blood#keeps the best score
```

## Read the log

`Captured.log_lines` gives all messages, the oldest first. It has each level, because there is no log level in a test:

```blood docs/snippets/services_tests.blood#limits the width and logs a warning
```

## The stand-ins

| Service | In a plug-in | In a test |
| --- | --- | --- |
| `Host` | `Host.Extism` | [`Host.Capture`](reference.md#hostcapture) |
| `Config` | `Config.Extism` | [`Config.Fixed`](reference.md#configfixed) |
| `Vars` | `Vars.Extism` | [`Vars.Memory`](reference.md#varsmemory) |
| `Http` | `Http.Extism` | [`Http.Fake`](reference.md#httpfake) |
| `WasiFs` | [`WasiFs.Wasi`](reference.md#wasifswasi) | [`WasiFs.Memory`](reference.md#wasifsmemory) |
| Your own service | The layer that calls the host | A layer that you write |

If a native test asks for `Live` or for an `Extism` layer, the test program stops and tells you that there is no Extism
kernel.

## Test the module too

A native test does not find a wrong export name, or a host that refuses a request. Call the module one time in a real
host before you publish it:

```sh
extism call greet.wasm greet --input Ada
```
