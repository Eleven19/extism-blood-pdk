import createPlugin from "@extism/extism";

const plugin = await createPlugin(new URL("greet.wasm", import.meta.url), {
  logger: console,
  logLevel: "info",
});

export async function greet(name) {
  const output = await plugin.call("greet", name);
  return output.text();
}
