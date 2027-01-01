/*
 * The Extism kernel functions, for Blood.
 *
 * An Extism plug-in must import these functions from the module
 * "extism:host/env". Blood 0.0.30 cannot name the import module of an
 * `extern service`, so this file does. It also copies bytes between the
 * plug-in's memory and the kernel's memory.
 */
#ifdef __wasm__
typedef __UINT8_TYPE__ uint8_t;
typedef __UINT32_TYPE__ uint32_t;
typedef __INT32_TYPE__ int32_t;
typedef __UINT64_TYPE__ uint64_t;
typedef __SIZE_TYPE__ size_t;
#else
#include <stddef.h>
#include <stdint.h>
#endif

uint64_t blood_extism_input_length(void);
void blood_extism_input_read(uint8_t *out, size_t length);
void blood_extism_output(const uint8_t *bytes, size_t length);
void blood_extism_error(const uint8_t *bytes, size_t length);
void blood_extism_log(uint32_t level, const uint8_t *bytes, size_t length);
uint64_t blood_extism_config_get(const uint8_t *key, size_t length);
uint64_t blood_extism_var_get(const uint8_t *key, size_t length);
void blood_extism_var_set(const uint8_t *key, size_t key_length,
                          const uint8_t *value, size_t value_length);
uint64_t blood_extism_http_request(const uint8_t *head, size_t head_length,
                                   const uint8_t *body, size_t body_length);
uint32_t blood_extism_http_status(void);
uint64_t blood_extism_http_headers(void);
uint64_t blood_extism_block_length(uint64_t block);
void blood_extism_block_read(uint64_t block, uint8_t *out, size_t length);
uint64_t blood_extism_block_store(const uint8_t *bytes, size_t length);
void blood_extism_block_free(uint64_t block);

#ifdef __wasm__

#define KERNEL(name) __attribute__((import_module("extism:host/env"), import_name(name)))

KERNEL("input_length") uint64_t kernel_input_length(void);
KERNEL("input_load_u8") uint32_t kernel_input_load_u8(uint64_t offset);
KERNEL("input_load_u64") uint64_t kernel_input_load_u64(uint64_t offset);
KERNEL("alloc") uint64_t kernel_alloc(uint64_t length);
KERNEL("store_u8") void kernel_store_u8(uint64_t offset, uint32_t byte);
KERNEL("store_u64") void kernel_store_u64(uint64_t offset, uint64_t word);
KERNEL("load_u8") uint32_t kernel_load_u8(uint64_t offset);
KERNEL("load_u64") uint64_t kernel_load_u64(uint64_t offset);
KERNEL("length") uint64_t kernel_length(uint64_t offset);
KERNEL("free") void kernel_free(uint64_t offset);
KERNEL("output_set") void kernel_output_set(uint64_t offset, uint64_t length);
KERNEL("error_set") void kernel_error_set(uint64_t offset);
KERNEL("config_get") uint64_t kernel_config_get(uint64_t key);
KERNEL("var_get") uint64_t kernel_var_get(uint64_t key);
KERNEL("var_set") void kernel_var_set(uint64_t key, uint64_t value);
KERNEL("http_request") uint64_t kernel_http_request(uint64_t head, uint64_t body);
KERNEL("http_status_code") int32_t kernel_http_status_code(void);
KERNEL("http_headers") uint64_t kernel_http_headers(void);
KERNEL("get_log_level") int32_t kernel_get_log_level(void);
KERNEL("log_trace") void kernel_log_trace(uint64_t offset);
KERNEL("log_debug") void kernel_log_debug(uint64_t offset);
KERNEL("log_info") void kernel_log_info(uint64_t offset);
KERNEL("log_warn") void kernel_log_warn(uint64_t offset);
KERNEL("log_error") void kernel_log_error(uint64_t offset);

/* Copies bytes from the kernel, eight bytes at a time, then the remainder. */
#define FROM_KERNEL(out, length, base, load64, load8)                          \
  do {                                                                         \
    uint64_t base_ = (base);                                                   \
    size_t i_ = 0;                                                             \
    for (; (length) - i_ >= 8; i_ += 8) {                                      \
      uint64_t word_ = (load64)(base_ + i_);                                   \
      __builtin_memcpy((out) + i_, &word_, 8);                                 \
    }                                                                          \
    for (; i_ < (length); i_++) (out)[i_] = (uint8_t)(load8)(base_ + i_);      \
  } while (0)

uint64_t blood_extism_input_length(void) { return kernel_input_length(); }

void blood_extism_input_read(uint8_t *out, size_t length) {
  FROM_KERNEL(out, length, 0, kernel_input_load_u64, kernel_input_load_u8);
}

/* Copies bytes into a new kernel block and returns its offset. */
static uint64_t to_kernel(const uint8_t *bytes, size_t length) {
  /* Offset 0 is the empty block, so skip the host call when there are no bytes. */
  if (length == 0) return 0;
  uint64_t block = kernel_alloc(length);
  /* Offset 0 is not a block. Stop here, or the copy overwrites kernel memory. */
  if (block == 0) __builtin_trap();
  size_t i = 0;
  for (; length - i >= 8; i += 8) {
    uint64_t word;
    __builtin_memcpy(&word, bytes + i, 8);
    kernel_store_u64(block + i, word);
  }
  for (; i < length; i++) kernel_store_u8(block + i, bytes[i]);
  return block;
}

/* The host reads the output and error blocks after the call, so they stay. */
void blood_extism_output(const uint8_t *bytes, size_t length) {
  kernel_output_set(to_kernel(bytes, length), length);
}

void blood_extism_error(const uint8_t *bytes, size_t length) {
  kernel_error_set(to_kernel(bytes, length));
}

/*
 * The host frees the block. An empty block has no offset to log, so skip it.
 * Also skip a message that the host would discard: the level of a host that
 * does not log is INT32_MAX.
 */
void blood_extism_log(uint32_t level, const uint8_t *bytes, size_t length) {
  if (length == 0 || (int32_t)level < kernel_get_log_level()) return;
  uint64_t block = to_kernel(bytes, length);
  switch (level) {
    case 0: kernel_log_trace(block); break;
    case 1: kernel_log_debug(block); break;
    case 2: kernel_log_info(block); break;
    case 3: kernel_log_warn(block); break;
    default: kernel_log_error(block); break;
  }
}

/* The host frees the key. The plug-in must free the block that it returns. */
uint64_t blood_extism_config_get(const uint8_t *key, size_t length) {
  return kernel_config_get(to_kernel(key, length));
}

uint64_t blood_extism_var_get(const uint8_t *key, size_t length) {
  return kernel_var_get(to_kernel(key, length));
}

/* The host frees both blocks. An empty value has the offset 0, which removes the variable. */
void blood_extism_var_set(const uint8_t *key, size_t key_length,
                          const uint8_t *value, size_t value_length) {
  uint64_t key_block = to_kernel(key, key_length);
  kernel_var_set(key_block, to_kernel(value, value_length));
}

/* The host frees both blocks. An empty body has the offset 0, which means no body. */
uint64_t blood_extism_http_request(const uint8_t *head, size_t head_length,
                                   const uint8_t *body, size_t body_length) {
  uint64_t head_block = to_kernel(head, head_length);
  return kernel_http_request(head_block, to_kernel(body, body_length));
}

uint32_t blood_extism_http_status(void) { return (uint32_t)kernel_http_status_code(); }

uint64_t blood_extism_http_headers(void) { return kernel_http_headers(); }

/* Offset 0 is not a block, and has the length 0. Do not ask the host, because Extism's JavaScript SDK
   can answer 1. */
uint64_t blood_extism_block_length(uint64_t block) { return block == 0 ? 0 : kernel_length(block); }

void blood_extism_block_read(uint64_t block, uint8_t *out, size_t length) {
  FROM_KERNEL(out, length, block, kernel_load_u64, kernel_load_u8);
}

uint64_t blood_extism_block_store(const uint8_t *bytes, size_t length) {
  return to_kernel(bytes, length);
}

void blood_extism_block_free(uint64_t block) {
  if (block != 0) kernel_free(block);
}

#else

/*
 * There is no Extism kernel in a native build. These definitions let native
 * tests link; the tests provide `extism_pdk.Host.Capture` and never get here.
 */
#include <stdio.h>
#include <stdlib.h>

static void no_kernel(void) {
  fputs("extism_pdk: no Extism kernel in a native build; "
        "provide extism_pdk.Host.Capture in tests\n", stderr);
  abort();
}

uint64_t blood_extism_input_length(void) { no_kernel(); return 0; }
void blood_extism_input_read(uint8_t *out, size_t length) { (void)out; (void)length; no_kernel(); }
void blood_extism_output(const uint8_t *bytes, size_t length) { (void)bytes; (void)length; no_kernel(); }
void blood_extism_error(const uint8_t *bytes, size_t length) { (void)bytes; (void)length; no_kernel(); }
void blood_extism_log(uint32_t level, const uint8_t *bytes, size_t length) {
  (void)level; (void)bytes; (void)length; no_kernel();
}
uint64_t blood_extism_config_get(const uint8_t *key, size_t length) {
  (void)key; (void)length; no_kernel(); return 0;
}
uint64_t blood_extism_var_get(const uint8_t *key, size_t length) {
  (void)key; (void)length; no_kernel(); return 0;
}
void blood_extism_var_set(const uint8_t *key, size_t key_length,
                          const uint8_t *value, size_t value_length) {
  (void)key; (void)key_length; (void)value; (void)value_length; no_kernel();
}
uint64_t blood_extism_http_request(const uint8_t *head, size_t head_length,
                                   const uint8_t *body, size_t body_length) {
  (void)head; (void)head_length; (void)body; (void)body_length; no_kernel(); return 0;
}
uint32_t blood_extism_http_status(void) { no_kernel(); return 0; }
uint64_t blood_extism_http_headers(void) { no_kernel(); return 0; }
uint64_t blood_extism_block_length(uint64_t block) { (void)block; no_kernel(); return 0; }
void blood_extism_block_read(uint64_t block, uint8_t *out, size_t length) {
  (void)block; (void)out; (void)length; no_kernel();
}
uint64_t blood_extism_block_store(const uint8_t *bytes, size_t length) {
  (void)bytes; (void)length; no_kernel(); return 0;
}
void blood_extism_block_free(uint64_t block) { (void)block; no_kernel(); }

#endif
