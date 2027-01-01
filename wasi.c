/*
 * WASI Preview 1 polyfill functions, for Blood.
 *
 * Blood 0.0.30 supports only `std.sys.Stdio` natively on `wasm32-wasip1`.
 * This file imports `wasi_snapshot_preview1` functions for Clock, Random, Env
 * and preopened-directory file I/O (`--allow-path` / `allowed_paths`).
 *
 * `wasm-ld` removes every function that a plug-in does not call, so plug-ins
 * that do not provide the WASI layers import nothing from `wasi_snapshot_preview1`.
 */
#ifdef __wasm__
typedef __UINT8_TYPE__ uint8_t;
typedef __UINT16_TYPE__ uint16_t;
typedef __UINT32_TYPE__ uint32_t;
typedef __INT32_TYPE__ int32_t;
typedef __UINT64_TYPE__ uint64_t;
typedef __INT64_TYPE__ int64_t;
typedef __SIZE_TYPE__ size_t;
typedef __UINTPTR_TYPE__ uintptr_t;
#ifndef NULL
#define NULL ((void *)0)
#endif
#else
#include <stddef.h>
#include <stdint.h>
#endif

uint64_t blood_wasi_clock_now(void);
int64_t blood_wasi_clock_wall(void);
void blood_wasi_clock_sleep(uint64_t ns);
int32_t blood_wasi_random_get(uint8_t *out, size_t length);
int32_t blood_wasi_environ_sizes(uint32_t *count, uint32_t *buf_size);
int32_t blood_wasi_environ_get(uint32_t *offsets, size_t count,
                               uint8_t *buf, size_t buf_size);
int32_t blood_wasi_args_sizes(uint32_t *count, uint32_t *buf_size);
int32_t blood_wasi_args_get(uint32_t *offsets, size_t count,
                            uint8_t *buf, size_t buf_size);
int32_t blood_wasi_fs_open(const uint8_t *path, size_t path_len, uint32_t mode);
int64_t blood_wasi_fs_read(int32_t fd, uint8_t *out, size_t cap);
int64_t blood_wasi_fs_write(int32_t fd, const uint8_t *bytes, size_t length);
void blood_wasi_fs_close(int32_t fd);
int32_t blood_wasi_fs_remove(const uint8_t *path, size_t path_len);
int32_t blood_wasi_fs_mkdir(const uint8_t *path, size_t path_len);
int64_t blood_wasi_fs_readdir(int32_t fd, uint64_t cookie, uint8_t *out, size_t cap);

#ifdef __wasm__

#define WASI(name) __attribute__((import_module("wasi_snapshot_preview1"), import_name(name)))

typedef struct {
  uint32_t ptr;
  uint32_t len;
} wasi_iovec_t;

typedef struct {
  uint8_t tag;
  uint8_t pad_[3];
  uint32_t name_len;
} wasi_prestat_t;

typedef struct {
  uint64_t userdata;
  uint8_t tag;
  uint8_t pad0_[7];
  uint32_t clock_id;
  uint32_t pad1_;
  uint64_t timeout;
  uint64_t precision;
  uint16_t flags;
  uint16_t pad2_[3];
} wasi_subscription_t;

typedef struct {
  uint64_t userdata;
  uint16_t error;
  uint8_t type;
  uint8_t pad0_[5];
  uint64_t nbytes;
  uint16_t flags;
  uint16_t pad1_[3];
} wasi_event_t;

_Static_assert(sizeof(wasi_iovec_t) == 8, "wasi_iovec_t must be 8 bytes");
_Static_assert(sizeof(wasi_prestat_t) == 8, "wasi_prestat_t must be 8 bytes");
_Static_assert(sizeof(wasi_subscription_t) == 48, "wasi_subscription_t must be 48 bytes");
_Static_assert(sizeof(wasi_event_t) == 32, "wasi_event_t must be 32 bytes");

WASI("clock_time_get")
uint32_t wasi_clock_time_get(uint32_t id, uint64_t precision, uint64_t *time);
WASI("poll_oneoff")
uint32_t wasi_poll_oneoff(const wasi_subscription_t *in, wasi_event_t *out,
                          uint32_t nsubscriptions, uint32_t *nevents);
WASI("random_get")
uint32_t wasi_random_get(uint8_t *buf, uint32_t buf_len);
WASI("environ_sizes_get")
uint32_t wasi_environ_sizes_get(uint32_t *count, uint32_t *buf_size);
WASI("environ_get")
uint32_t wasi_environ_get(uint32_t *environ, uint8_t *environ_buf);
WASI("args_sizes_get")
uint32_t wasi_args_sizes_get(uint32_t *count, uint32_t *buf_size);
WASI("args_get")
uint32_t wasi_args_get(uint32_t *argv, uint8_t *argv_buf);
WASI("fd_prestat_get")
uint32_t wasi_fd_prestat_get(uint32_t fd, wasi_prestat_t *prestat);
WASI("fd_prestat_dir_name")
uint32_t wasi_fd_prestat_dir_name(uint32_t fd, uint8_t *path, uint32_t path_len);
WASI("path_open")
uint32_t wasi_path_open(uint32_t dirfd, uint32_t dirflags, const uint8_t *path,
                        uint32_t path_len, uint32_t oflags, uint64_t rights_base,
                        uint64_t rights_inheriting, uint32_t fdflags, uint32_t *opened_fd);
WASI("fd_read")
uint32_t wasi_fd_read(uint32_t fd, const wasi_iovec_t *iovs, uint32_t iovs_len,
                      uint32_t *nread);
WASI("fd_write")
uint32_t wasi_fd_write(uint32_t fd, const wasi_iovec_t *iovs, uint32_t iovs_len,
                       uint32_t *nwritten);
WASI("fd_close")
uint32_t wasi_fd_close(uint32_t fd);
WASI("path_unlink_file")
uint32_t wasi_path_unlink_file(uint32_t dirfd, const uint8_t *path, uint32_t path_len);
WASI("path_create_directory")
uint32_t wasi_path_create_directory(uint32_t dirfd, const uint8_t *path, uint32_t path_len);
WASI("fd_readdir")
uint32_t wasi_fd_readdir(uint32_t fd, uint8_t *buf, uint32_t buf_len,
                         uint64_t cookie, uint32_t *bufused);

#define WASI_ERRNO_BADF 8
#define WASI_ERRNO_INVAL 28
#define WASI_ERRNO_NOENT 44

#define WASI_OFLAGS_CREAT 1u
#define WASI_OFLAGS_DIRECTORY 2u
#define WASI_OFLAGS_TRUNC 8u

#define WASI_RIGHT_FD_READ (1ull << 1)
#define WASI_RIGHT_FD_WRITE (1ull << 6)
#define WASI_RIGHT_FD_READDIR (1ull << 14)

uint64_t blood_wasi_clock_now(void) {
  uint64_t ts = 0;
  (void)wasi_clock_time_get(1, 1, &ts);
  return ts;
}

int64_t blood_wasi_clock_wall(void) {
  uint64_t ts = 0;
  (void)wasi_clock_time_get(0, 1, &ts);
  return (int64_t)ts;
}

void blood_wasi_clock_sleep(uint64_t ns) {
  if (ns == 0) return;
  wasi_subscription_t sub;
  __builtin_memset(&sub, 0, sizeof(sub));
  sub.clock_id = 1;
  sub.timeout = ns;
  sub.precision = 1;
  wasi_event_t ev;
  uint32_t nevents = 0;
  (void)wasi_poll_oneoff(&sub, &ev, 1, &nevents);
}

int32_t blood_wasi_random_get(uint8_t *out, size_t length) {
  if (length == 0) return 0;
  return (int32_t)wasi_random_get(out, (uint32_t)length);
}

int32_t blood_wasi_environ_sizes(uint32_t *count, uint32_t *buf_size) {
  return (int32_t)wasi_environ_sizes_get(count, buf_size);
}

/* Converts absolute pointers filled by WASI into offsets from `buf`. */
static int32_t rebase_ptrs(uint32_t *offsets, size_t count, const uint8_t *buf, size_t buf_size) {
  uintptr_t base = (uintptr_t)buf;
  for (size_t i = 0; i < count; i++) {
    uintptr_t p = (uintptr_t)offsets[i];
    if (p < base || p - base > buf_size) return WASI_ERRNO_INVAL;
    offsets[i] = (uint32_t)(p - base);
  }
  return 0;
}

int32_t blood_wasi_environ_get(uint32_t *offsets, size_t count,
                               uint8_t *buf, size_t buf_size) {
  if (count == 0) return 0;
  uint32_t err = wasi_environ_get(offsets, buf);
  if (err != 0) return (int32_t)err;
  return rebase_ptrs(offsets, count, buf, buf_size);
}

int32_t blood_wasi_args_sizes(uint32_t *count, uint32_t *buf_size) {
  return (int32_t)wasi_args_sizes_get(count, buf_size);
}

int32_t blood_wasi_args_get(uint32_t *offsets, size_t count,
                            uint8_t *buf, size_t buf_size) {
  if (count == 0) return 0;
  uint32_t err = wasi_args_get(offsets, buf);
  if (err != 0) return (int32_t)err;
  return rebase_ptrs(offsets, count, buf, buf_size);
}

/* Trims leading and trailing '/' (and leading "./") into a normalized slice. */
static void normalize_path(const uint8_t *p, size_t len,
                           const uint8_t **out_p, size_t *out_len) {
  while (len > 0 && p[0] == '/') { p++; len--; }
  while (len >= 2 && p[0] == '.' && p[1] == '/') { p += 2; len -= 2; }
  while (len > 0 && p[len - 1] == '/') len--;
  if (len == 1 && p[0] == '.') len = 0;
  *out_p = p;
  *out_len = len;
}

/* Finds the preopened directory with the longest matching prefix for `path`. */
static int32_t resolve_preopen(const uint8_t *path, size_t path_len,
                               uint32_t *out_fd,
                               const uint8_t **out_rel, size_t *out_rel_len) {
  const uint8_t *np = NULL;
  size_t nlen = 0;
  normalize_path(path, path_len, &np, &nlen);

  int32_t best_fd = -1;
  size_t best_prefix = 0;
  int has_root_match = 0;
  const uint8_t *best_rel = NULL;
  size_t best_rel_len = 0;

  uint8_t name_buf[1024];
  for (uint32_t fd = 3; fd < 1024; fd++) {
    wasi_prestat_t prestat;
    uint32_t err = wasi_fd_prestat_get(fd, &prestat);
    if (err == WASI_ERRNO_BADF) break;
    if (err != 0 || prestat.tag != 0) continue;
    if (prestat.name_len > sizeof(name_buf)) continue;
    if (wasi_fd_prestat_dir_name(fd, name_buf, prestat.name_len) != 0) continue;
    size_t raw_len = prestat.name_len;
    while (raw_len > 0 && name_buf[raw_len - 1] == 0) raw_len--;

    const uint8_t *mp = NULL;
    size_t mlen = 0;
    normalize_path(name_buf, raw_len, &mp, &mlen);

    if (mlen == 0) {
      if (!has_root_match && best_fd < 0) {
        best_fd = (int32_t)fd;
        has_root_match = 1;
        best_rel = np;
        best_rel_len = nlen;
      }
      continue;
    }

    if (nlen < mlen) continue;
    int match = 1;
    for (size_t i = 0; i < mlen; i++) {
      if (np[i] != mp[i]) { match = 0; break; }
    }
    if (!match) continue;
    if (nlen > mlen && np[mlen] != '/') continue;

    if (best_fd < 0 || mlen > best_prefix || has_root_match) {
      best_fd = (int32_t)fd;
      best_prefix = mlen;
      has_root_match = 0;
      const uint8_t *rp = np + mlen;
      size_t rlen = nlen - mlen;
      while (rlen > 0 && rp[0] == '/') { rp++; rlen--; }
      best_rel = rp;
      best_rel_len = rlen;
    }
  }

  if (best_fd < 0) return -WASI_ERRNO_NOENT;
  *out_fd = (uint32_t)best_fd;
  *out_rel = best_rel;
  *out_rel_len = best_rel_len;
  return 0;
}

int32_t blood_wasi_fs_open(const uint8_t *path, size_t path_len, uint32_t mode) {
  uint32_t dirfd = 0;
  const uint8_t *rel = NULL;
  size_t rel_len = 0;
  int32_t r = resolve_preopen(path, path_len, &dirfd, &rel, &rel_len);
  if (r < 0) return r;

  static const uint8_t dot[1] = {'.'};
  if (rel_len == 0) {
    if (mode != 2) return -WASI_ERRNO_INVAL;
    rel = dot;
    rel_len = 1;
  }

  uint32_t oflags = 0;
  uint64_t rights = 0;
  if (mode == 0) {
    rights = WASI_RIGHT_FD_READ;
  } else if (mode == 1) {
    oflags = WASI_OFLAGS_CREAT | WASI_OFLAGS_TRUNC;
    rights = WASI_RIGHT_FD_WRITE;
  } else if (mode == 2) {
    oflags = WASI_OFLAGS_DIRECTORY;
    rights = WASI_RIGHT_FD_READDIR;
  } else {
    return -WASI_ERRNO_INVAL;
  }

  uint32_t opened = 0;
  uint32_t err = wasi_path_open(dirfd, 1, rel, (uint32_t)rel_len, oflags, rights, rights, 0, &opened);
  if (err != 0) return -(int32_t)err;
  return (int32_t)opened;
}

int64_t blood_wasi_fs_read(int32_t fd, uint8_t *out, size_t cap) {
  if (cap == 0) return 0;
  wasi_iovec_t iov = {(uint32_t)(uintptr_t)out, (uint32_t)cap};
  uint32_t nread = 0;
  uint32_t err = wasi_fd_read((uint32_t)fd, &iov, 1, &nread);
  if (err != 0) return -(int64_t)err;
  return (int64_t)nread;
}

int64_t blood_wasi_fs_write(int32_t fd, const uint8_t *bytes, size_t length) {
  if (length == 0) return 0;
  wasi_iovec_t iov = {(uint32_t)(uintptr_t)bytes, (uint32_t)length};
  uint32_t nwritten = 0;
  uint32_t err = wasi_fd_write((uint32_t)fd, &iov, 1, &nwritten);
  if (err != 0) return -(int64_t)err;
  return (int64_t)nwritten;
}

void blood_wasi_fs_close(int32_t fd) {
  if (fd >= 0) (void)wasi_fd_close((uint32_t)fd);
}

int32_t blood_wasi_fs_remove(const uint8_t *path, size_t path_len) {
  uint32_t dirfd = 0;
  const uint8_t *rel = NULL;
  size_t rel_len = 0;
  int32_t r = resolve_preopen(path, path_len, &dirfd, &rel, &rel_len);
  if (r < 0) return r;
  if (rel_len == 0) return -WASI_ERRNO_INVAL;
  uint32_t err = wasi_path_unlink_file(dirfd, rel, (uint32_t)rel_len);
  return err == 0 ? 0 : -(int32_t)err;
}

int32_t blood_wasi_fs_mkdir(const uint8_t *path, size_t path_len) {
  uint32_t dirfd = 0;
  const uint8_t *rel = NULL;
  size_t rel_len = 0;
  int32_t r = resolve_preopen(path, path_len, &dirfd, &rel, &rel_len);
  if (r < 0) return r;
  if (rel_len == 0) return -WASI_ERRNO_INVAL;
  uint32_t err = wasi_path_create_directory(dirfd, rel, (uint32_t)rel_len);
  return err == 0 ? 0 : -(int32_t)err;
}

int64_t blood_wasi_fs_readdir(int32_t fd, uint64_t cookie, uint8_t *out, size_t cap) {
  if (cap == 0) return 0;
  uint32_t used = 0;
  uint32_t err = wasi_fd_readdir((uint32_t)fd, out, (uint32_t)cap, cookie, &used);
  if (err != 0) return -(int64_t)err;
  return (int64_t)used;
}

#else

#include <stdio.h>
#include <stdlib.h>

static void no_wasi(void) {
  fputs("extism_pdk: no WASI runtime in a native build; "
        "provide std.sys.Clock.Fixed, std.sys.Random.Fixed, std.sys.Env.Fixed or extism_pdk.WasiFs.Memory in tests\n",
        stderr);
  abort();
}

uint64_t blood_wasi_clock_now(void) { no_wasi(); return 0; }
int64_t blood_wasi_clock_wall(void) { no_wasi(); return 0; }
void blood_wasi_clock_sleep(uint64_t ns) { (void)ns; no_wasi(); }
int32_t blood_wasi_random_get(uint8_t *out, size_t length) {
  (void)out; (void)length; no_wasi(); return 0;
}
int32_t blood_wasi_environ_sizes(uint32_t *count, uint32_t *buf_size) {
  (void)count; (void)buf_size; no_wasi(); return 0;
}
int32_t blood_wasi_environ_get(uint32_t *offsets, size_t count,
                               uint8_t *buf, size_t buf_size) {
  (void)offsets; (void)count; (void)buf; (void)buf_size; no_wasi(); return 0;
}
int32_t blood_wasi_args_sizes(uint32_t *count, uint32_t *buf_size) {
  (void)count; (void)buf_size; no_wasi(); return 0;
}
int32_t blood_wasi_args_get(uint32_t *offsets, size_t count,
                            uint8_t *buf, size_t buf_size) {
  (void)offsets; (void)count; (void)buf; (void)buf_size; no_wasi(); return 0;
}
int32_t blood_wasi_fs_open(const uint8_t *path, size_t path_len, uint32_t mode) {
  (void)path; (void)path_len; (void)mode; no_wasi(); return 0;
}
int64_t blood_wasi_fs_read(int32_t fd, uint8_t *out, size_t cap) {
  (void)fd; (void)out; (void)cap; no_wasi(); return 0;
}
int64_t blood_wasi_fs_write(int32_t fd, const uint8_t *bytes, size_t length) {
  (void)fd; (void)bytes; (void)length; no_wasi(); return 0;
}
void blood_wasi_fs_close(int32_t fd) { (void)fd; no_wasi(); }
int32_t blood_wasi_fs_remove(const uint8_t *path, size_t path_len) {
  (void)path; (void)path_len; no_wasi(); return 0;
}
int32_t blood_wasi_fs_mkdir(const uint8_t *path, size_t path_len) {
  (void)path; (void)path_len; no_wasi(); return 0;
}
int64_t blood_wasi_fs_readdir(int32_t fd, uint64_t cookie, uint8_t *out, size_t cap) {
  (void)fd; (void)cookie; (void)out; (void)cap; no_wasi(); return 0;
}

#endif
