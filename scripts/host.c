/*
 * A small Extism host, over libextism, which uses Wasmtime.
 *
 *   host PLUGIN FUNCTION INPUT [CONFIG_JSON]
 *
 * PLUGIN is a .wasm file, or an Extism manifest in JSON.
 *
 * Calls the function two times on one plug-in, without WASI, because a host
 * can keep a plug-in for many calls. Prints one line for each call: "ok" and
 * the output, or "error" and the message.
 *
 * The plug-in can import one function from this host: `shout`, which returns
 * its text in capital letters.
 */
#ifdef _WIN32
#define _CRT_SECURE_NO_WARNINGS /* Permits fopen. */
#include <fcntl.h>
#include <io.h>
#endif

#include <extism.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_file(const char *path, size_t *length) {
  FILE *file = fopen(path, "rb");
  if (!file) return NULL;
  uint8_t *bytes = NULL;
  long end = fseek(file, 0, SEEK_END) == 0 ? ftell(file) : -1;
  if (end > 0 && fseek(file, 0, SEEK_SET) == 0 && (bytes = malloc((size_t)end))) {
    *length = fread(bytes, 1, (size_t)end, file);
  }
  fclose(file);
  return bytes;
}

static void shout(ExtismCurrentPlugin *plugin, const ExtismVal *inputs, ExtismSize n_inputs,
                  ExtismVal *outputs, ExtismSize n_outputs, void *data) {
  (void)n_inputs, (void)n_outputs, (void)data;
  ExtismMemoryHandle text = (ExtismMemoryHandle)inputs[0].v.i64;
  ExtismSize length = extism_current_plugin_memory_length(plugin, text);
  ExtismMemoryHandle reply = extism_current_plugin_memory_alloc(plugin, length);
  /* The memory can move when it grows, so get its address after the allocation. */
  uint8_t *memory = extism_current_plugin_memory(plugin);
  for (ExtismSize i = 0; i < length; i++) {
    uint8_t c = memory[text + i];
    memory[reply + i] = c >= 'a' && c <= 'z' ? c - 32 : c;
  }
  outputs[0].v.i64 = (int64_t)reply;
}

int main(int argc, char **argv) {
  if (argc != 4 && argc != 5) {
    fprintf(stderr, "usage: %s PLUGIN FUNCTION INPUT [CONFIG_JSON]\n", argv[0]);
    return 2;
  }
#ifdef _WIN32
  /* Without this, Windows writes "\r\n" for each "\n". */
  _setmode(_fileno(stdout), _O_BINARY);
#endif
  size_t length = 0;
  uint8_t *wasm = read_file(argv[1], &length);
  if (!wasm) {
    fprintf(stderr, "cannot read %s\n", argv[1]);
    return 2;
  }
  ExtismValType i64 = ExtismValType_I64;
  ExtismFunction *function = extism_function_new("shout", &i64, 1, &i64, 1, shout, NULL, NULL);
  const ExtismFunction *functions[] = {function};
  char *message = NULL;
  ExtismPlugin *plugin = extism_plugin_new(wasm, length, functions, 1, false, &message);
  free(wasm);
  if (!plugin) {
    fprintf(stderr, "cannot load the plug-in: %s\n", message);
    extism_plugin_new_error_free(message);
    return 2;
  }
  extism_plugin_allow_http_response_headers(plugin);
  if (argc == 5 &&
      !extism_plugin_config(plugin, (const uint8_t *)argv[4], strlen(argv[4]))) {
    fprintf(stderr, "cannot set the config\n");
    return 2;
  }
  for (int i = 0; i < 2; i++) {
    if (extism_plugin_call(plugin, argv[2], (const uint8_t *)argv[3], strlen(argv[3])) == 0) {
      printf("ok %.*s\n", (int)extism_plugin_output_length(plugin),
             (const char *)extism_plugin_output_data(plugin));
    } else {
      const char *error = extism_plugin_error(plugin);
      printf("error %s\n", error ? error : "(no message)");
    }
  }
  extism_plugin_free(plugin);
  return 0;
}
