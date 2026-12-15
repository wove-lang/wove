// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
// Require the real called entries and fixture setup prerequisites without enabling features.
static inline void status_available(void) {
 (void)&stat64;
 (void)&fstat64;
 (void)&lstat64;
 (void)&fstatat64;
 (void)&ftruncate;
 (void)&symlink;
 (void)&mkdir;
 (void)&open;
 (void)AT_SYMLINK_NOFOLLOW; (void)O_DIRECTORY;
 (void)sizeof(struct stat64);
}
