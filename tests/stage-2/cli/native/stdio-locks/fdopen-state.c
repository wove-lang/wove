/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "fdopen-oracle.h"
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

/* Visibility-only builds retain the actual header failure without compiling unused POSIX oracle operations. */
#if defined(WOVE_TEST_FDOPEN)
static int fdopen_guard_owned = -1;

/* Fatal input validation leaves this independently owned descriptor live and its data unchanged. */
static void fdopen_guard_cleanup(void) {
 bool retained = fdopen_descriptor_open(fdopen_guard_owned) && fdopen_contents(fdopen_guard_owned, false);
 int closed = close(fdopen_guard_owned);
 fdopen_guard_owned = -1;
 if (!retained || closed != 0) { abort(); }
 (void)fputs("fdopen input preserved\n", stderr);
}

/* Register cleanup before handing a raw descriptor to either pre-entry guard. */
int fdopen_guard_descriptor(void) {
 fdopen_guard_owned = fdopen_new_descriptor();
 if (fdopen_guard_owned < 0) { return -1; }
 /* Registration failure has not transferred the descriptor to Wove or a stream. */
 if (atexit(fdopen_guard_cleanup) != 0) {
  (void)close(fdopen_guard_owned);
  fdopen_guard_owned = -1;
  return -1;
 }
 return fdopen_guard_owned;
}
#endif
