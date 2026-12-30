// Calls the example plug-ins in the small host of the documentation site. Run scripts/site.sh first,
// because it builds the plug-ins.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { Host } from "../site/static/host.js";

const load = (name) =>
  new WebAssembly.Module(readFileSync(new URL(`../site/plugins/${name}.wasm`, import.meta.url)));
const asks = (answer) => answer.calls.map((call) => call.asks);

const greet = load("greet");
const greeted = new Host().call(greet, "greet", '{"name":"Zoë and Ada"}', { greeting: "Good morning" }, {});
assert.equal(greeted.code, 0);
assert.equal(greeted.output, '{"greeting":"Good morning, Zoë and Ada!"}');
assert(asks(greeted).includes('log_info("greeting Zoë and Ada")'));

const refused = new Host().call(greet, "greet", '{"name":""}', {}, {});
assert.equal(refused.code, 1);
assert.equal(refused.error, "Refusal.NoName");

const count = load("count");
const host = new Host();
assert.equal(host.call(count, "count", "", {}, {}).output, "1");
assert.equal(host.call(count, "count", "", {}, {}).output, "2");

// Extism's JavaScript SDK can answer 1 for the length of offset 0, which is not a block.
class NullPageHost extends Host {
  imports(config, user) {
    const imports = super.imports(config, user);
    const { length } = imports["extism:host/env"];
    imports["extism:host/env"].length = (offset) => (offset === 0n ? 1n : length(offset));
    return imports;
  }
}
assert.equal(new NullPageHost().call(count, "count", "", {}, {}).output, "1");

const loud = new Host().call(load("loud"), "loud", "hello", {}, { shout: (text) => text.toUpperCase() });
assert.equal(loud.output, "HELLO!");
assert(asks(loud).includes('shout("hello")'));

console.log("ok: the plug-ins run in the host of the site");
