# The Blood you need

You know Extism, but Blood is new to you. This page explains the four ideas that each plug-in uses. For the rest of
the language, run `blood guide`.

## A function says what it needs

A Blood function cannot reach the host in secret. Its type lists each service that it uses:

```blood docs/snippets/services.blood#greeting_word
```

`needs { extism_pdk.Config }` means: whoever calls this function must have a `Config`. If you remove the clause, the
function does not compile. You can read the type of a plug-in function and know if it sends HTTP requests.

A service is a list of functions, without their code. This is one of the five services of this package, complete:

```blood config.blood#Config
```

## A layer does the work

A layer is the code behind a service. One service can have more than one layer. `Config` has two:

- `Config.Extism` asks the Extism host.
- `Config.Fixed` has the values that you give it, for tests.

The function above does not know which one it gets.

## `provide` connects them

`provide` selects the layers for the code in its block. A plug-in does it one time, in the function that it exports:

```diagram
services-layers
```

```blood examples/greet/greet.blood#greet
```

[`Live`](reference.md#live) is all the Extism layers together. A test selects different layers:

```blood docs/snippets/services_tests.blood#uses the greeting from the config
```

## A function says how it can fail

`fails` lists the failures, and `fail` causes one:

```blood docs/snippets/functions.blood#receipt
```

The caller must do something with a failure. There are four usual ways:

| You write | It means |
| --- | --- |
| `receipt(order)?` | Pass the failure to my caller. |
| `receipt(order) ?? other` | Use `other` if it fails. |
| `receipt(order) catch { .. }` | Do something for each failure. |
| `try receipt(order)` | Give me a `Result`, with the value or the failure. |

The helpers of this package take a `Result`, so you write `try` before the call in `run_text`, `run_json` and
`run_bytes`.

## Small things that look strange

- The last expression of a function is its result. There is no semicolon.
- `{ name => greeting(name) }` is a function without a name.
- `"Hello, $name"` puts a value into text, and `"${order.item}"` puts an expression.
- `.None` is short for `Option.None` where the type is known.
- There are no imports. You write `extism_pdk.Config` in full.
