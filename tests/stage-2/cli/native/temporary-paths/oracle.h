/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_TEMPORARY_PATHS_ORACLE_H
#define WOVE_TEMPORARY_PATHS_ORACLE_H
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Observation storage bounds only these short fixture-owned relative templates. */
static unsigned char fixture_before[64];
static unsigned char *fixture_base;
static uint32_t fixture_length;
static uint32_t fixture_start;
static uint32_t fixture_end;

/* Record original backing and guards; this copy is never passed to a native creator. */
static inline bool fixture_prepare(const unsigned char *bytes, uint32_t length,
	uint32_t start, uint32_t end)
{
	if (length > sizeof(fixture_before) || start >= end || end > length) return false;
	memcpy(fixture_before, bytes, length);
	fixture_base = (unsigned char *)bytes;
	fixture_length = length;
	fixture_start = start;
	fixture_end = end;
	return true;
}

/* Compare the complete original storage except the native six-character replacement. */
static inline bool fixture_template(int suffix)
{
	const unsigned char *zero = memchr(fixture_before + fixture_start, 0,
		fixture_end - fixture_start);
	if (zero == NULL || suffix < 0 || (uint32_t)(suffix + 6) > (uint32_t)(zero - fixture_before)) return false;
	uint32_t replacement = (uint32_t)(zero - fixture_before) - (uint32_t)suffix - 6;
	/* Prefix, suffix, terminator and guards are all independent of random bytes. */
	for (uint32_t i = 0; i < fixture_length; ++i) {
		if ((i < replacement || i >= replacement + 6) && fixture_base[i] != fixture_before[i]) return false;
	}
	return true;
}

/* Inspect the real descriptor and original mutation, then close and remove on every path. */
static inline bool fixture_file(int fd, const unsigned char *bytes, uint32_t length, int suffix, int flags)
{
	if (fd < 0) return false;
	bool valid = bytes == fixture_base && length == fixture_length && fixture_template(suffix);
	struct stat info;
	if (fstat(fd, &info) != 0 || !S_ISREG(info.st_mode) || (info.st_mode & 0077) != 0) valid = false;
	int status_flags = fcntl(fd, F_GETFL);
	int descriptor_flags = fcntl(fd, F_GETFD);
	if (status_flags < 0 || descriptor_flags < 0 || (status_flags & O_ACCMODE) != O_RDWR) valid = false;
	/* Flag-bearing calls must preserve both explicit zero and caller-selected native flags. */
	if (flags >= 0) {
		if (((descriptor_flags & FD_CLOEXEC) != 0) != ((flags & O_CLOEXEC) != 0)) valid = false;
		if ((status_flags & O_APPEND) != (flags & O_APPEND)) valid = false;
	}
	if (close(fd) != 0) valid = false;
	if (unlink((const char *)fixture_base + fixture_start) != 0) valid = false;
	return valid;
}

/* Invalid templates/suffixes retain native failure and errno without leaking unexpected success. */
static inline bool fixture_file_failure(int fd, int observed_errno)
{
	/* A surprising success still owns a descriptor/path and must clean both. */
	if (fd >= 0) {
		int closed = close(fd);
		int removed = unlink((const char *)fixture_base + fixture_start);
		(void)closed;
		(void)removed;
		return false;
	}
	return fd == -1 && observed_errno == EINVAL &&
		memcmp(fixture_base, fixture_before, fixture_length) == 0;
}

/* The returned pointer is the original mutable template; consume it before the owner is reused. */
static inline bool fixture_directory(char *result, int observed_errno, bool failure)
{
	bool present = result != NULL;
	bool valid = failure ? !present && observed_errno == EINVAL :
		present && result == (char *)fixture_base + fixture_start && fixture_template(0);
	/* Inspect and remove any directory created by this call, including an unexpected success. */
	if (present) {
		struct stat info;
		if (stat((char *)fixture_base + fixture_start, &info) != 0 ||
			!S_ISDIR(info.st_mode) || (info.st_mode & 0077) != 0) valid = false;
		if (rmdir((char *)fixture_base + fixture_start) != 0) valid = false;
	}
	if (failure && memcmp(fixture_base, fixture_before, fixture_length) != 0) valid = false;
	return valid;
}
#endif
