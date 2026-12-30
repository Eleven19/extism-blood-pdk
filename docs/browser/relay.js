import createPlugin from "@extism/extism";

export async function relay(url, text) {
  const plugin = await createPlugin(new URL("relay.wasm", import.meta.url), {
    config: { url },
    allowedHosts: [new URL(url).hostname],
    allowHttpResponseHeaders: true,
  });
  const output = await plugin.call("relay", text);
  return output.text();
}
