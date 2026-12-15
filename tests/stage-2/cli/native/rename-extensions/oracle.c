/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "oracle.h"
#if defined(WOVE_TEST_RENAME)
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
struct rename_fixture {
 int actual_old, actual_new, reference_old, reference_new;
 bool root_owned;
 int expected_result, expected_errno;
};
static unsigned live;
static bool cleanup_ok = true;
static const unsigned char source_data[] = {0, 255, 42};
static const unsigned char target_data[] = {43, 0, 254};

/* Remove only names beneath the directory this context successfully created. */
void rename_drop(rename_fixture *context) {
 if (context == NULL) return;
 int saved = errno;
 int descriptors[] = {context->actual_old, context->actual_new, context->reference_old, context->reference_new};
 /* Every descriptor belongs to a private fixture subdirectory and is closed exactly here. */
 for (unsigned index = 0; index < sizeof descriptors / sizeof descriptors[0]; ++index) {
  int fd = descriptors[index];
  /* Partial construction may leave an unacquired directory slot. */
  if (fd >= 0) {
   if (unlinkat(fd, "source", 0) != 0 && errno != ENOENT) cleanup_ok = false;
   if (unlinkat(fd, "target", 0) != 0 && errno != ENOENT) cleanup_ok = false;
   if (close(fd) != 0) cleanup_ok = false;
  }
 }
 /* A failed mkdir never grants permission to clean an existing unrelated directory. */
 if (context->root_owned) {
  const char *directories[] = {"wove-rename-fixture/ao", "wove-rename-fixture/an", "wove-rename-fixture/ro", "wove-rename-fixture/rn"};
  /* These are the only four subdirectories this constructor can create. */
  for (unsigned index = 0; index < sizeof directories / sizeof directories[0]; ++index) {
   if (rmdir(directories[index]) != 0 && errno != ENOENT) cleanup_ok = false;
  }
  if (rmdir("wove-rename-fixture") != 0) cleanup_ok = false;
 }
 --live;
 free(context);
 errno = saved;
}

/* Seed one exact private file; this helper owns its descriptor until close. */
static bool seed(int directory, const char *name, const unsigned char *data, size_t length) {
 int fd = openat(directory, name, O_WRONLY | O_CREAT | O_EXCL, 0600);
 if (fd < 0) return false;
 bool valid = write(fd, data, length) == (ssize_t)length;
 return close(fd) == 0 && valid;
}

/* Acquire a context only beneath a newly created root in this staged build directory. */
static rename_fixture *create(void) {
 rename_fixture *context = calloc(1, sizeof *context);
 if (context == NULL) return NULL;
 ++live;
 context->actual_old = context->actual_new = context->reference_old = context->reference_new = -1;
 if (mkdir("wove-rename-fixture", 0700) != 0) { rename_drop(context); return NULL; }
 context->root_owned = true;
 const char *directories[] = {"wove-rename-fixture/ao", "wove-rename-fixture/an", "wove-rename-fixture/ro", "wove-rename-fixture/rn"};
 int *descriptors[] = {&context->actual_old, &context->actual_new, &context->reference_old, &context->reference_new};
 /* Any partial acquisition is released through the same fixture owner destructor. */
 for (unsigned index = 0; index < sizeof directories / sizeof directories[0]; ++index) {
  if (mkdir(directories[index], 0700) != 0 || (*descriptors[index] = open(directories[index], O_RDONLY | O_DIRECTORY)) < 0) {
   rename_drop(context);
   return NULL;
  }
 }
 return context;
}

/* Create equal binary source files with absent destinations for successful no-replace moves. */
rename_fixture *rename_empty(void) {
 rename_fixture *context = create();
 if (context == NULL) return NULL;
 /* Both native paths begin with independent identical contents. */
 if (!seed(context->actual_old, "source", source_data, sizeof source_data) ||
     !seed(context->reference_old, "source", source_data, sizeof source_data)) {
  rename_drop(context);
  return NULL;
 }
 return context;
}

/* Add independent existing destinations whose bytes must survive no-replace rejection. */
rename_fixture *rename_conflict(void) {
 rename_fixture *context = rename_empty();
 if (context == NULL) return NULL;
 /* Failed seeding transfers no partial owner to Wove. */
 if (!seed(context->actual_new, "target", target_data, sizeof target_data) ||
     !seed(context->reference_new, "target", target_data, sizeof target_data)) {
  rename_drop(context);
  return NULL;
 }
 return context;
}

/* Return the actual source directory descriptor, without transferring close responsibility. */
int rename_old_directory(const rename_fixture *context) { return context->actual_old; }

/* Preserve the independently supplied actual destination directory descriptor. */
int rename_new_directory(const rename_fixture *context) { return context->actual_new; }

/* Run the original selected native reference with every caller-supplied flag bit. */
bool rename_prepare(rename_fixture *context, unsigned int flags) {
 errno = EDOM;
#if defined(WOVE_RENAME_AT2)
 context->expected_result = renameat2(context->reference_old, "source", context->reference_new, "target", flags);
#elif defined(WOVE_RENAME_ATX)
 context->expected_result = renameatx_np(context->reference_old, "source", context->reference_new, "target", flags);
#elif defined(WOVE_RENAME_X)
 context->expected_result = renamex_np("wove-rename-fixture/ro/source", "wove-rename-fixture/rn/target", flags);
#elif defined(WOVE_RENAME_AT)
 (void)flags;
 context->expected_result = renameat(context->reference_old, "source", context->reference_new, "target");
#else
 (void)flags;
 context->expected_result = rename("wove-rename-fixture/ro/source", "wove-rename-fixture/rn/target");
#endif
 context->expected_errno = errno;
 return true;
}

/* Compare both absence and complete binary contents without accepting an unrelated I/O failure. */
static bool same_file(int actual_directory, int reference_directory, const char *name) {
 int actual = openat(actual_directory, name, O_RDONLY);
 int actual_errno = errno;
 int reference = openat(reference_directory, name, O_RDONLY);
 int reference_errno = errno;
 /* Each successful observation descriptor is released even when its peer is absent. */
 if (actual < 0 || reference < 0) {
  if (actual >= 0) close(actual);
  if (reference >= 0) close(reference);
  return actual < 0 && reference < 0 && actual_errno == ENOENT && reference_errno == ENOENT;
 }
 unsigned char first[4], second[4];
 ssize_t first_count = read(actual, first, sizeof first);
 ssize_t second_count = read(reference, second, sizeof second);
 bool valid = first_count >= 0 && first_count == second_count && first_count <= 3 &&
  memcmp(first, second, (size_t)first_count) == 0;
 int first_close = close(actual), second_close = close(reference);
 return valid && first_close == 0 && second_close == 0;
}

/* Preserve exact native status/errno and the entire source and destination publication state. */
bool rename_observe(const rename_fixture *context, int actual, int actual_errno) {
 return actual == context->expected_result && actual_errno == context->expected_errno &&
  same_file(context->actual_old, context->reference_old, "source") &&
  same_file(context->actual_new, context->reference_new, "target");
}

/* Require the native existing-destination rejection instead of accepting an arbitrary failure. */
bool rename_rejected_existing(const rename_fixture *context) {
 return context->expected_result == -1 && context->expected_errno == EEXIST;
}

/* Require a real successful move rather than merely matching an unsupported native result. */
bool rename_succeeded(const rename_fixture *context) { return context->expected_result == 0; }

/* No fixture root or owned descriptor may remain after the final Wove owner scope. */
bool rename_clean(void) {
 struct stat value;
 return cleanup_ok && live == 0 && lstat("wove-rename-fixture", &value) == -1 && errno == ENOENT;
}
#endif

#if defined(WOVE_TEST_RENAME_FLAGS)
#include <stdio.h>

#if defined(RENAME_NOREPLACE)
/* Return the actual public native flag value without a numeric mirror. */
unsigned int fixture_RENAME_NOREPLACE(void) { return RENAME_NOREPLACE; }
#endif

#if defined(RENAME_EXCHANGE)
/* Return the actual public native flag value without a numeric mirror. */
unsigned int fixture_RENAME_EXCHANGE(void) { return RENAME_EXCHANGE; }
#endif

#if defined(RENAME_WHITEOUT)
/* Return the actual public native flag value without a numeric mirror. */
unsigned int fixture_RENAME_WHITEOUT(void) { return RENAME_WHITEOUT; }
#endif

#if defined(RENAME_EXCL)
/* Return the actual public native flag value without a numeric mirror. */
unsigned int fixture_RENAME_EXCL(void) { return RENAME_EXCL; }
#endif

#if defined(RENAME_SWAP)
/* Return the actual public native flag value without a numeric mirror. */
unsigned int fixture_RENAME_SWAP(void) { return RENAME_SWAP; }
#endif

#if defined(RENAME_SECLUDE)
/* Return the actual public native flag value without a numeric mirror. */
unsigned int fixture_RENAME_SECLUDE(void) { return RENAME_SECLUDE; }
#endif

#if defined(RENAME_NOFOLLOW_ANY)
/* Return the actual public native flag value without a numeric mirror. */
unsigned int fixture_RENAME_NOFOLLOW_ANY(void) { return RENAME_NOFOLLOW_ANY; }
#endif

#if defined(RENAME_RESOLVE_BENEATH)
/* Return the actual public native flag value without a numeric mirror. */
unsigned int fixture_RENAME_RESOLVE_BENEATH(void) { return RENAME_RESOLVE_BENEATH; }
#endif

#endif
