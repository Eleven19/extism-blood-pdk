/*
 * A small Extism host, over libextism, which uses Wasmtime.
 *
 *   host PLUGIN.wasm FUNCTION INPUT [CONFIG_JSON]
 *
 * Calls the function two times on one plug-in, without WASI, because a host
 * can keep a plug-in for many calls. Prints one line for each call: "ok" and
 * the output, or "error" and the message.
 */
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

int main(int argc, char **argv) {
  if (argc != 4 && argc != 5) {
    fprintf(stderr, "usage: %s PLUGIN.wasm FUNCTION INPUT [CONFIG_JSON]\n", argv[0]);
    return 2;
  }
  size_t length = 0;
  uint8_t *wasm = read_file(argv[1], &length);
  if (!wasm) {
    fprintf(stderr, "cannot read %s\n", argv[1]);
    return 2;
  }
  char *message = NULL;
  ExtismPlugin *plugin = extism_plugin_new(wasm, length, NULL, 0, false, &message);
  free(wasm);
  if (!plugin) {
    fprintf(stderr, "cannot load the plug-in: %s\n", message);
    extism_plugin_new_error_free(message);
    return 2;
  }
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
