/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#ifndef WOVE_FILE_READ_FIXTURE_H
#define WOVE_FILE_READ_FIXTURE_H
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

static int fixture_mode;
static int fixture_opens;
static int fixture_reads;
static int fixture_closes;
static int fixture_flags;
static int fixture_bad_count;

/* Create deterministic binary input without involving the intercepted operations. */
static inline int32_t fixture_prepare(int32_t length, int32_t mode) {
	int fd = open("input.dat", O_WRONLY | O_CREAT | O_TRUNC, 0600);
	if (fd < 0) return 0;
	for (int32_t i = 0; i < length;) {
		unsigned char bytes[4096];
		int32_t count = length - i < 4096 ? length - i : 4096;
		for (int32_t j = 0; j < count; ++j) bytes[j] = (unsigned char)((i + j) * 17 + 3);
		if (write(fd, bytes, (size_t)count) != count) { close(fd); return 0; }
		i += count;
	}
	if (close(fd) != 0) return 0;
	fixture_mode = mode;
	fixture_opens = fixture_reads = fixture_closes = fixture_flags = fixture_bad_count = 0;
	return 1;
}

/* Change the stamped path before the production open, retaining a live original inode. */
static inline int32_t fixture_change(void) {
	if (fixture_mode == 4) {
		if (rename("input.dat", "previous.dat") != 0) return 0;
		int fd = open("input.dat", O_WRONLY | O_CREAT | O_TRUNC, 0600);
		if (fd < 0) return 0;
		if (ftruncate(fd, 70000) != 0) { close(fd); return 0; }
		return close(fd) == 0;
	}
	if (fixture_mode == 10 || fixture_mode == 11) {
		return truncate("input.dat", fixture_mode == 10 ? 69999 : 70001) == 0;
	}
	return 1;
}

/* Observe the production flags and optionally refuse acquisition. */
static inline int fixture_open(const char *path, int flags, ...) {
	++fixture_opens;
	fixture_flags = flags;
	if (fixture_mode == 7) { errno = EACCES; return -1; }
	if (fixture_mode == 9) return open(".", flags);
	return open(path, flags, 0);
}

/* Fail the exact descriptor query independently of path stat. */
static inline int fixture_fstat(int fd, struct stat *info) {
	if (fixture_mode == 8) { errno = EIO; return -1; }
	return fstat(fd, info);
}

/* Keep real POSIX reads while injecting deterministic interruption, short progress and changes. */
static inline ssize_t fixture_read(int fd, void *bytes, size_t count) {
	++fixture_reads;
	if (count == 0 || count > 32768) fixture_bad_count = 1;
	if (fixture_mode == 1 && fixture_reads == 1) { errno = EINTR; return -1; }
	if (fixture_mode == 13 && fixture_reads == 4) { errno = EINTR; return -1; }
	if (fixture_mode == 14 && fixture_reads == 4) { errno = EIO; return -1; }
	if (fixture_mode == 1 && count > 97) count = 97;
	if (fixture_mode == 2 && fixture_reads == 1 && truncate("input.dat", 35000) != 0) return -1;
	if (fixture_mode == 3 && fixture_reads == 1 && truncate("input.dat", 70001) != 0) return -1;
	if (fixture_mode == 5 && fixture_reads == 2) { errno = EIO; return -1; }
	return read(fd, bytes, count);
}

/* Release the real descriptor exactly once even when reporting a close failure. */
static inline int fixture_close(int fd) {
	++fixture_closes;
	int status = close(fd);
	if (fixture_mode == 6) { errno = EIO; return -1; }
	if (fixture_mode == 12) { errno = EINTR; return -1; }
	return status;
}

/* Assert acquisition count, bounded requests, close ownership and the unchanged open flags. */
static inline int32_t fixture_counts(int32_t opens, int32_t reads, int32_t closes) {
	return !fixture_bad_count && fixture_opens == opens && fixture_reads == reads && fixture_closes == closes &&
		(opens == 0 || fixture_flags == (O_RDONLY | O_NONBLOCK | O_CLOEXEC));
}

#define open fixture_open
#define fstat fixture_fstat
#define read fixture_read
#define close fixture_close
#endif
