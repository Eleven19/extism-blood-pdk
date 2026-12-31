# HTTP

A plug-in cannot open a connection. It asks the host to send a request, and the host decides.

```diagram
http-flow
```

```blood docs/snippets/services.blood#page
```

## Let the plug-in send

A host refuses all requests by default. It must allow each server. In the Extism CLI:

```sh
extism call page.wasm page --input https://example.com/ --allow-host example.com
```

In the manifest of a host program:

```json
{
  "wasm": [{ "path": "page.wasm" }],
  "allowed_hosts": ["example.com", "*.example.org"]
}
```

In a web page, more conditions apply. See [Run in a browser](browser.md#send-http-requests).

## Send a method, headers and a body

`Http.send` takes an [`HttpRequest`](reference.md#httprequest). Only `url` is necessary:

```blood docs/snippets/services.blood#send_note
```

Write the method in capital letters. Some hosts send it as you write it. If a header occurs more than one time, the
plug-in sends only the last value.

## Send and read JSON

[`HttpRequest.post_json`](reference.md#httprequestpost_json) makes a `POST` request, and
[`HttpResponse.json`](reference.md#httpresponsejson) decodes the answer:

```blood docs/snippets/services.blood#Note,Draft,NoteError,add_note
```

## What can go wrong

A status such as 404 is a normal answer, so examine `response.status`.

These problems stop the call, and the plug-in cannot handle them:

- The host does not allow the server.
- The host gets no answer.
- The answer is larger than the host allows.

The host program gets the error, and can try again.

## Read the headers of the answer

`response.header("content-type")` finds a header, in capital or small letters. Most hosts do not give the headers to a
plug-in, and then the result is `.None`. To turn them on:

- In the Extism CLI, use `--enable-http-response-headers`.
- In a `libextism` host, call `extism_plugin_allow_http_response_headers`.
- In the JavaScript SDK, set `allowHttpResponseHeaders: true`.

## Test it

[`Http.Fake`](reference.md#httpfake) sends nothing. It gives each request to your function, and that function makes the
answer:

```blood docs/snippets/services_tests.blood#adds a note
```

To test the request, look at it in the function. The function cannot use variables from the test:

```blood docs/snippets/services_tests.blood#sends the token
```
