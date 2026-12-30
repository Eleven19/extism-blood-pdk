import createPlugin from "@extism/extism";

const plugin = await createPlugin(new URL("count.wasm", import.meta.url));
let last = Promise.resolve();

// Starts each call after the one before it ends, also if that one failed.
export function count() {
  const next = last.then(async () => (await plugin.call("count")).text());
  last = next.catch(() => {});
  return next;
}
