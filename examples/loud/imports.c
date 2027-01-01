/*
 * The functions that this plug-in imports from its host.
 *
 * An Extism plug-in must import them from the module "extism:host/user". Blood
 * 0.0.30 cannot name the module of an import, so each function has one HOST_FN
 * line here. Blood calls the function `host_NAME`. Extism passes text and bytes
 * as the offset of a block, in a uint64_t.
 */
#ifdef __wasm__
typedef __UINT64_TYPE__ uint64_t;
#define HOST_FN(result, name, params, args)                              \
  __attribute__((import_module("extism:host/user"), import_name(#name))) \
  result import_##name params;                                           \
  result host_##name params { return import_##name args; }
#else
/* There is no host in a native test. The test provides another layer. */
#include <stdint.h>
#define HOST_FN(result, name, params, args) \
  result host_##name params { __builtin_trap(); }
#endif

HOST_FN(uint64_t, shout, (uint64_t text), (text))
