# Examples

Four complete plug-ins are in the repository. CI builds each of them, and calls it in two Extism hosts.

## greet

Takes a name as JSON, and returns a greeting. The first word can come from the [config](config.md).

```blood examples/greet/greet.blood
```

```blood examples/greet/greet_tests.blood
```

## count

Counts its calls in a [variable](vars.md).

```blood examples/count/count.blood
```

```blood examples/count/count_tests.blood
```

## relay

Sends its input to the server in the config, and returns the answer. It uses [HTTP](http.md).

```blood examples/relay/relay.blood
```

```blood examples/relay/relay_tests.blood
```

## loud

Calls a [function that only its host has](host-functions.md).

```blood examples/loud/loud.blood
```

```blood examples/loud/loud_tests.blood
```

## Run them

You need the tools of [Build and run](build.md). Then:

```sh
git clone https://github.com/Eleven19/extism-blood-pdk.git
cd extism-blood-pdk
blood test
blood build greet.greet --target wasm32-unknown-unknown --emit cdylib -o greet.wasm
extism call greet.wasm greet --input '{"name":"Ada"}'
```
