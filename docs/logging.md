# Logging

`Host.log` sends a message to the host's log:

```blood docs/snippets/services.blood#resize
```

The levels are `.Trace`, `.Debug`, `.Info`, `.Warn` and `.Error`.

## Who sees a message

The host selects the lowest level that it shows, and what it does with a message. In the Extism CLI, the option is
`--log-level`:

```sh
extism call resize.wasm resize --input 5000 --log-level debug
```

The plug-in asks for the level first. A message below it stays in the plug-in, so it costs little. An empty message is
not sent.

A log message is not an answer. To tell the caller that something went wrong, let the function fail. See
[Input, output and errors](functions.md#write-your-own-error-messages).

## Test it

`Captured.log_lines` gives the messages of all levels:

```blood docs/snippets/services_tests.blood#limits the width and logs a warning
```
