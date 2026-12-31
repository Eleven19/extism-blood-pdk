# Input, output and errors

An Extism function takes bytes and returns bytes. It also returns an exit code: `0` for a good result. Three helpers do
this work for you.

| Helper | Your function takes | Your function returns |
| --- | --- | --- |
| [`run_text`](reference.md#run_text) | `str` | `str` |
| [`run_json`](reference.md#run_json) | A type that derives `std.Json` | A type that derives `std.Json` |
| [`run_bytes`](reference.md#run_bytes) | `[u8]` | `Vec<u8>` |

```diagram
call-lifecycle
```

## Take and return JSON

Derive `std.Json` for the types of the input and the output:

```blood docs/snippets/functions.blood#Order,Receipt,receipt,run_receipt
```

`run_json` finds the types from your function. If the input is not valid, `receipt` does not run, and the host gets an
error message that tells what is wrong.

## Write your own error messages

A failure becomes the error message, as its `Show` text. If you derive `Show`, that text is the name, such as
`OrderError.NoItems`. For a message that people can read, implement `Show`:

```blood docs/snippets/functions.blood#OrderError,Show for OrderError
```

The host now gets `we do not sell cake`:

```blood docs/snippets/functions_tests.blood#explains a refusal
```

## Take and return bytes

```blood docs/snippets/functions.blood#reversed,run_reversed
```

`reversed` cannot fail, but `run_bytes` needs a `Result`. `Result<Vec<u8>, str>.Ok(..)` makes one. The same is true for
`run_text`: write `Result<str, str>.Ok(..)`.

## Do it without a helper

The helpers use only public functions, so you can write your own:

```blood docs/snippets/functions.blood#run_size
```

- [`input_text`](reference.md#input_text) reads the input as text, and `Host.input` reads it as bytes.
- [`output_text`](reference.md#output_text) sets the output. If you set it more than one time, the last one wins.
- [`fail_with`](reference.md#fail_with) sets the error message and returns `1`.

## Export more than one function

A module can have many functions. Write one exported function for each:

```blood docs/snippets/exports.blood#greet,export_receipt,export_reversed
```

Put all names in the `ffi` line of `package.blood`:

```blood
ffi: Ffi { symbols: ["greet", "receipt", "reversed"] }
```

One `blood build` puts all of them in the module. You can give it the name of the package alone:

```sh
blood build greet --target wasm32-unknown-unknown --emit cdylib -o greet.wasm
```
