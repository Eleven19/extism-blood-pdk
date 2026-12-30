/*
 * The host function `shout` for the Extism CLI, as a plug-in:
 *
 *   extism call loud.wasm loud --link extism:host/user=shout.wasm
 *
 * Returns the text in capital letters. host.c has the same function.
 */
#include <stdint.h>

#define KERNEL(name) __attribute__((import_module("extism:host/env"), import_name(name)))

KERNEL("alloc") uint64_t kernel_alloc(uint64_t length);
KERNEL("length") uint64_t kernel_length(uint64_t block);
KERNEL("load_u8") uint32_t kernel_load(uint64_t offset);
KERNEL("store_u8") void kernel_store(uint64_t offset, uint32_t byte);

__attribute__((export_name("shout"))) uint64_t shout(uint64_t text) {
  uint64_t length = kernel_length(text);
  uint64_t reply = kernel_alloc(length);
  for (uint64_t i = 0; i < length; i++) {
    uint32_t c = kernel_load(text + i);
    kernel_store(reply + i, c >= 'a' && c <= 'z' ? c - 32 : c);
  }
  return reply;
}
