# Run in a browser

A web page can be the host of your plug-in. The page loads the plug-in and calls it on the reader's computer, so you need
no server program. Any server that sends static files is sufficient, such as GitHub Pages.

[Extism's JavaScript SDK](https://github.com/extism/js-sdk) does the work of the host. This guide uses its version
2.0.0-rc13, with version 0.3.0 or later of this package. With an older version of this package, a config value or a
variable that does not exist can look like one byte.

```diagram
browser-architecture
```

## Make the page

This page calls the plug-in of [Start a plug-in](start.md). Put these two files and `greet.wasm` in one directory.

```js docs/browser/greet.js
```

```html docs/browser/index.html
```

The import map tells the browser where the SDK is. If you use a bundler, install `@extism/extism` from npm, and remove the
import map.

A browser does not load modules from `file:` addresses, so start a server in the directory:

```sh
python3 -m http.server 8000
```

Open <http://localhost:8000>. The output is `Hello, Ada!`, and the console of the browser shows the log message. An empty
name gives `Plugin-originated error: Refusal.NoName`.

## Publish it

Copy the directory to your server. Two things are important:

- The server must send `greet.wasm` with the content type `application/wasm` or `application/octet-stream`.
- The page above gets the SDK from jsDelivr. To have no other server, copy `dist/browser/mod.js` from the npm package
  into your directory, and change the address in the import map.

## Give settings to the plug-in

The second argument of `createPlugin` has the options of the host:

| Option | What it does |
| --- | --- |
| `config` | Gives the values that [`Config`](config.md) reads, such as `{ greeting: "Hey" }`. |
| `logger`, `logLevel` | Select where the [log](logging.md) goes, and the lowest level. Without `logLevel`, there is no log. |
| `functions` | Adds [host functions](#add-host-functions). |
| `allowedHosts` | Lets the plug-in [send HTTP requests](#send-http-requests) to these servers. |

The first argument must be a `URL`, or a full address. The SDK reads a short name such as `"greet.wasm"` as a file on the
disk, and a browser has none.

## Make one call at a time

A plug-in can do only one call at a time. If a second call starts before the first one ends, both can give the output of
the second. Wait for each call with `await`. If the reader can start a call at any time, put the calls in a queue:

```js docs/browser/count.js
```

The [variables](vars.md) stay in the plug-in object. They are lost when the reader closes or loads the page again. Each
`createPlugin` makes a new plug-in, with its own variables.

## Add host functions

Your functions go in the module `extism:host/user`. This is `shout` for the plug-in of [Host functions](host-functions.md):

```js docs/browser/loud.js
```

`context.read` gets the block that the plug-in sent, and is `null` for an empty one. `context.store` makes a block for the
answer.

## Send HTTP requests

The plug-in of this example sends its input to the address in its config. See [`relay`](examples.md#relay).

```js docs/browser/relay.js
```

There are three conditions:

- `allowedHosts` must have the name of the server, without the port. Without it, the call fails.
- The browser must have [JavaScript Promise Integration](https://github.com/WebAssembly/js-promise-integration), because
  the plug-in waits for the answer. We tested Chrome 160, Firefox 162 and WebKit 27.2, and all have it. To examine a
  browser, use `"Suspending" in WebAssembly`.
- If the server is not the server of your page, it must permit your page with
  [CORS](https://developer.mozilla.org/en-US/docs/Web/HTTP/Guides/CORS) headers.

Do not put a secret token in the config. The reader can see all that the page has.

## Long calls

A call runs on the thread of the page, so the page does not react until the call ends. The SDK can use a worker, with
`runInWorker: true`. That needs a page that is
[isolated from other origins](https://developer.mozilla.org/en-US/docs/Web/API/Window/crossOriginIsolated), and thus two
headers from your server. GitHub Pages cannot set them. We did not test a worker in a browser.
