# How it works

A WebAssembly module cannot reach anything outside its own memory. It has only the functions that its host gives it.
Extism is an agreement about those functions, and this package is the plug-in side of that agreement.

## One call

Call the plug-in below, and read what goes through the wall. The left side is the plug-in, and the right side is the
host.

```demo
greet
```

1. The host puts the input in its own memory, and calls `greet`.
2. The plug-in asks for the length of the input, and copies it, eight bytes at a time.
3. Your function runs. Each use of a service becomes one or more calls to the host.
4. The plug-in copies the output into the host's memory, and tells the host where it is.
5. The plug-in returns `0`. The host reads the output.

Names such as `config_get` belong to the Extism kernel. You do not use them. The `Extism` layers call them for you.

## Blocks

Two WebAssembly modules cannot read the memory of each other. Thus the host has a third memory, and both sides copy data
through it. A piece of that memory is a block, and its offset is a number that a function can take and return.

```diagram
blocks-memory
```

Somebody must free each block. This package follows the rules of Extism:

| Block | Who frees it |
| --- | --- |
| The input, the output and the error message | The host, after the call |
| A log message | The host |
| A config key, a variable key or a variable value | The host |
| The two parts of an HTTP request | The host |
| A value that the host returns | The plug-in |

You see blocks only if you [call host functions of your own](host-functions.md#make-a-service).

## Layers

The package has three levels:

```diagram
three-layers
```

1. `Host`, `Config`, `Vars` and `Http` are services. Your code uses these.
2. The `Extism` layers do the work of each service with blocks and kernel functions.
3. [`Kernel`](reference.md#kernel) is the list of kernel functions, and `shim.c` imports them.

[`Live`](reference.md#live) is all of them together. In a native test, the stand-ins replace levels 2 and 3, so the test
needs no WebAssembly.

The linker removes the kernel functions that a plug-in does not use. A plug-in that does not send HTTP requests does not
import `http_request`.

## Why there is a C file

Extism requires that a plug-in import the kernel functions from the module `extism:host/env`. Blood 0.0.28 always uses
the module `env`, and we found no way to change it. The C file
[`shim.c`](https://github.com/Eleven19/extism-blood-pdk/blob/main/shim.c) names the module. It also copies the bytes.

This is why `blood pkg add` needs `--allow-ffi`. If Blood gets a way to name the module of an import, the C file can go.

## Traps

If Blood code stops with a trap, such as a number that is too large for its type, the call stops too. The host reports a
WebAssembly error, and not your error message. Load the plug-in again before you call it again.
