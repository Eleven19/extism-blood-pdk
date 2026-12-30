// Runs the code of the browser guide in Extism's JavaScript SDK. Use scripts/browser_test.sh, because
// it builds the plug-ins and installs the SDK.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { createServer } from "node:http";

// A browser gets the plug-ins from a server. Here they are files, which fetch of Node cannot read.
const { fetch } = globalThis;
globalThis.fetch = async (resource, options) => {
  if (!String(resource).startsWith("file:")) return fetch(resource, options);
  return new Response(readFileSync(resource), { headers: { "content-type": "application/wasm" } });
};
const { count } = await import("./count.js");
const { greet } = await import("./greet.js");
const { loud } = await import("./loud.js");
const { relay } = await import("./relay.js");

assert.equal(await greet("Ada"), "Hello, Ada!");
await assert.rejects(greet(""), { message: "Plugin-originated error: Refusal.NoName" });
assert.equal(await greet("Zoë"), "Hello, Zoë!");

assert.deepEqual(await Promise.all([count(), count(), count()]), ["1", "2", "3"]);

assert.equal(await loud("hello"), "HELLO!");

const server = createServer((request, response) => {
  request.setEncoding("utf8");
  let body = "";
  request.on("data", (part) => (body += part));
  request.on("end", () => response.end(`${request.method} ${body}`));
});
await new Promise((ready) => server.listen(0, "127.0.0.1", ready));
assert.equal(await relay(`http://127.0.0.1:${server.address().port}/`, "hello"), "POST hello");
server.closeAllConnections();
server.close();

// The page and the test use the same version of the SDK.
const { version } = JSON.parse(readFileSync(new URL("node_modules/@extism/extism/package.json", import.meta.url)));
assert(readFileSync(new URL("index.html", import.meta.url), "utf8").includes(`/@extism/extism@${version}/`));

console.log("ok: the browser guide, in Extism's JavaScript SDK");
