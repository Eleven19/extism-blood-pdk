# Variables

`Vars` keeps data from one call to the next. The host has the data, until it unloads the plug-in.

This is the example [`count`](examples.md#count). Call it more than one time:

```demo
count
```

Its work is in one function:

```blood examples/count/count.blood#next
```

```diagram
vars-lifetime
```

## Select a type

| You keep | Read | Write |
| --- | --- | --- |
| Text | [`Vars.get_text`](reference.md#varsget_text) | [`Vars.set_text`](reference.md#varsset_text) |
| Numbers, and types that derive `std.Json` | [`Vars.get_json`](reference.md#varsget_json) | [`Vars.set_json`](reference.md#varsset_json) |
| Bytes | `Vars.get` | `Vars.set` |

Each read returns `.None` if there is no variable. `Vars.remove` removes one.

```blood docs/snippets/services.blood#Score,best
```

## Limits

- Extism cannot keep an empty value. If you set one, it removes the variable.
- The host limits the size of all variables together. The default is 1 MiB.
- A host can turn variables off.

If a value does not fit, or if variables are off, `set` stops the call. The plug-in cannot handle that error. If the size
of your data has no limit, delete old data before you add more.

## Test it

[`Vars.Memory`](reference.md#varsmemory) starts with no variables, and keeps them for one `provide` block:

```blood docs/snippets/services_tests.blood#keeps the best score
```
