import createPlugin from "@extism/extism";

const plugin = await createPlugin(new URL("loud.wasm", import.meta.url), {
  functions: {
    "extism:host/user": {
      shout(context, block) {
        const text = context.read(block)?.text() ?? "";
        return context.store(text.toUpperCase());
      },
    },
  },
});

export async function loud(text) {
  const output = await plugin.call("loud", text);
  return output.text();
}
