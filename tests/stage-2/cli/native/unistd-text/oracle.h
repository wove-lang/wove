// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_UNISTD_TEXT_ORACLE_H
#define WOVE_UNISTD_TEXT_ORACLE_H
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <util.h>
#else
#include <pty.h>
#endif
_Static_assert(_Generic(&readlink, ssize_t (*)(const char *, char *, size_t): 1, default: 0), "readlink prototype");
_Static_assert(_Generic(&readlinkat, ssize_t (*)(int, const char *, char *, size_t): 1, default: 0), "readlinkat prototype");
_Static_assert(_Generic(&getcwd, char *(*)(char *, size_t): 1, default: 0), "getcwd prototype");
_Static_assert(_Generic(&getlogin, char *(*)(void): 1, default: 0), "getlogin prototype");
_Static_assert(_Generic(&ttyname, char *(*)(int): 1, default: 0), "ttyname prototype");
_Static_assert(_Generic(&ttyname_r, int (*)(int, char *, size_t): 1, default: 0), "ttyname_r prototype");
static ssize_t (* volatile oracle_readlink)(const char *, char *, size_t) = readlink;
static ssize_t (* volatile oracle_readlinkat)(int, const char *, char *, size_t) = readlinkat;
static char *(* volatile oracle_getcwd)(char *, size_t) = getcwd;
static char *(* volatile oracle_getlogin)(void) = getlogin;
static char *(* volatile oracle_ttyname)(int) = ttyname;
static int (* volatile oracle_ttyname_r)(int, char *, size_t) = ttyname_r;

typedef struct fixture_unistd_text {
 int fd[4];
 int saved_errno;
 bool directory, link;
 bool present;
 int expected_errno;
 size_t expected_length;
 char expected[4096];
 int observations;
} fixture_unistd_text;
static int fixture_live, fixture_drops, fixture_cleanup_errors;
static const char fixture_directory[] = "wove-text-fixture";
static const char fixture_link[] = "wove-text-fixture/link";
static const char fixture_missing[] = "wove-text-fixture/missing";

// Release only acquired handles and created nodes; never attach a controlling terminal or login session.
static inline void text_drop(fixture_unistd_text *context) {
 if (!context) return;
 int saved = context->saved_errno;
 if (context->link && unlinkat(context->fd[2], "link", 0) != 0) ++fixture_cleanup_errors;
 for (int i = 0; i < 4; ++i) {
  if (context->fd[i] >= 0) {
   int fd = context->fd[i];
   if (close(fd) != 0) ++fixture_cleanup_errors;
   errno = 0;
   if (fcntl(fd, F_GETFD) != -1 || errno != EBADF) ++fixture_cleanup_errors;
  }
 }
 if (context->directory && rmdir(fixture_directory) != 0) ++fixture_cleanup_errors;
 --fixture_live;
 ++fixture_drops;
 free(context);
 errno = saved;
}

// Own one private PTY pair, one directory/link and one non-terminal descriptor for the whole family.
static inline fixture_unistd_text *text_new(bool fail_after_pty) {
 int saved = errno;
 fixture_unistd_text *context = calloc(1, sizeof(*context));
 if (!context) { errno = saved; return NULL; }
 ++fixture_live;
 context->saved_errno = saved;
 for (int i = 0; i < 4; ++i) context->fd[i] = -1;
 int master = -1, slave = -1;
 if (openpty(&master, &slave, NULL, NULL, NULL) != 0) { text_drop(context); return NULL; }
 context->fd[0] = master;
 context->fd[1] = slave;
 if (fail_after_pty) { text_drop(context); return NULL; }
 if (mkdir(fixture_directory, 0700) != 0) { text_drop(context); return NULL; }
 context->directory = true;
 context->fd[2] = open(fixture_directory, O_RDONLY | O_DIRECTORY);
 if (context->fd[2] < 0) { text_drop(context); return NULL; }
 if (symlinkat("../target with \xce\xbb bytes", context->fd[2], "link") != 0) {
  text_drop(context); return NULL;
 }
 context->link = true;
 context->fd[3] = open("/dev/null", O_RDONLY);
 if (context->fd[3] < 0) { text_drop(context); return NULL; }
 errno = saved;
 return context;
}

// Lend the real terminal or a non-terminal while the scoped owner retains every handle.
static inline int text_fd(const fixture_unistd_text *context, int kind) {
 return kind < 0 ? -1 : context->fd[kind ? 3 : 1];
}

// Lend the private directory for relative readlinkat calls.
static inline int text_directory(const fixture_unistd_text *context) {
 return context->fd[2];
}

// Initialize all backing so every ignored or unwritten byte remains defined.
static inline void text_fill(char *buffer, size_t count) {
 memset(buffer, 0x5a, count);
}

// Check the complete suffix outside the capacity, including failures and small-buffer calls.
static inline bool text_guard(const char *buffer, size_t count, size_t capacity) {
 if (capacity >= count) return false;
 for (size_t i = capacity; i < count; ++i) {
  if ((unsigned char)buffer[i] != 0x5a) return false;
 }
 return true;
}

// Compare exact native signed lengths/errors and raw bytes; readlink never promises a terminator.
static inline bool text_read(fixture_unistd_text *context, int route, const char *buffer,
 size_t count, size_t capacity, ssize_t actual, int actual_errno) {
 char expected[2049];
 if (!capacity || capacity > 2048 || !text_guard(buffer, count, capacity)) return false;
 text_fill(expected, sizeof(expected));
 errno = EDOM;
 ssize_t result;
 if (route == 0) result = oracle_readlink(fixture_link, expected, capacity);
 else if (route == 1) result = oracle_readlinkat(context->fd[2], "link", expected, capacity);
 else if (route == 2) result = oracle_readlink(fixture_missing, expected, capacity);
 else result = oracle_readlinkat(-1, "link", expected, capacity);
 int result_errno = errno;
 if (actual != result || actual_errno != result_errno) return false;
 if ((route < 2 && result <= 0) || (route >= 2 && result >= 0)) return false;
 if (result >= 0) {
  if ((size_t)result > capacity || memcmp(buffer, expected, (size_t)result) != 0) return false;
  if ((size_t)result < capacity && (unsigned char)buffer[result] != 0x5a) return false;
 }
 ++context->observations;
 return true;
}

// Retain the native ttyname_r error-number contract and inspect output only on success.
static inline bool text_terminal(fixture_unistd_text *context, int fd, const char *buffer,
 size_t count, size_t capacity, int actual, int actual_errno) {
 char expected[2049];
 if (!capacity || capacity > 2048 || !text_guard(buffer, count, capacity)) return false;
 text_fill(expected, sizeof(expected));
 errno = EDOM;
 int result = oracle_ttyname_r(fd, expected, capacity);
 int result_errno = errno;
 if (actual != result || actual_errno != result_errno) return false;
 if (fd == context->fd[1] && capacity == 2048 && result != 0) return false;
 if (result == 0) {
  const char *end = memchr(expected, '\0', capacity);
  if (!end || memcmp(buffer, expected, (size_t)(end - expected) + 1) != 0) return false;
 }
 ++context->observations;
 return true;
}

// Save independent native text before the subject call can reuse its static or caller-owned backing.
static inline bool text_prepare(fixture_unistd_text *context, int kind, int fd, size_t capacity) {
 char scratch[2049];
 if (kind == 0 && (!capacity || capacity > 2048)) return false;
 char *result;
 text_fill(scratch, sizeof(scratch));
 errno = EDOM;
 if (kind == 0) result = oracle_getcwd(scratch, capacity);
 else if (kind == 1) result = oracle_ttyname(fd);
 else result = oracle_getlogin();
 context->expected_errno = errno;
 if ((kind == 0 && capacity == 2048) || (kind == 1 && fd == context->fd[1])) {
  if (!result) return false;
 }
 context->present = result != NULL;
 context->expected_length = result ? strlen(result) : 0;
 if (context->expected_length >= sizeof(context->expected)) return false;
 if (context->present) memcpy(context->expected, result, context->expected_length + 1);
 errno = EDOM;
 return true;
}

// Legitimate later library calls may reuse static buffers; no returned library string is written by the fixture.
static inline void text_clobber(const fixture_unistd_text *context) {
 (void)oracle_ttyname(context->fd[0]);
 (void)oracle_getlogin();
}

// Distinguish an absent snapshot from a present empty one before any byte access.
static inline bool text_presence(fixture_unistd_text *context, bool absent, int actual_errno) {
 if (context->present == absent || context->expected_errno != actual_errno) return false;
 if (absent) ++context->observations;
 return true;
}

// Compare owned bytes after the caller's buffer and potential static text have been reused.
static inline bool text_snapshot(fixture_unistd_text *context, const void *bytes, size_t count) {
 if (!context->present || count != context->expected_length) return false;
 if (count && memcmp(bytes, context->expected, count) != 0) return false;
 ++context->observations;
 return true;
}

// Every expected route ran, or the deliberate early return completed exactly one bounded read.
static inline bool text_complete(const fixture_unistd_text *context, bool early) {
 return context->observations == (early ? 1 : 20);
}

// Constructor failure and normal/early scope exit must each release their owned resources exactly once.
static inline bool text_clean(int drops) {
 return fixture_live == 0 && fixture_drops == drops && fixture_cleanup_errors == 0;
}
#endif
