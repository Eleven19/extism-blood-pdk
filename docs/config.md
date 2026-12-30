# Config

The config is a list of names and values that the host gives to a plug-in. It is for settings, such as an address or a
token. It does not change during a call.

```blood docs/snippets/services.blood#greeting_word
```

`Config.get` returns `.None` if there is no value, and `??` gives the value to use then. Extism does not tell a plug-in
that a value is empty, so an empty value is also `.None`.

## Read a number

Each value is text. Parse it, and let the caller know if it is wrong:

```blood docs/snippets/services.blood#page_size
```

## Set the config

In the Extism CLI, use one `--config` for each value:

```sh
extism call greet.wasm greet --input '{"name":"Ada"}' --config greeting=Hey
```

In a host program, set `config` in the manifest:

```json
{
  "wasm": [{ "path": "greet.wasm" }],
  "config": { "greeting": "Hey" }
}
```

## Test it

[`Config.Fixed`](reference.md#configfixed) has the values that you give it:

```blood docs/snippets/services_tests.blood#reads a number from the config
```
