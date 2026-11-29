// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_TEST_UTIME_ORACLE_H
#define WOVE_TEST_UTIME_ORACLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/stat.h>
#include <time.h>
#include <utime.h>

_Static_assert(_Generic(&utime, int (*)(const char *, const struct utimbuf *): 1, default: 0),
	"utime prototype");
_Static_assert(_Generic(((struct utimbuf *)0)->actime, time_t: 1, default: 0)
	&& _Generic(((struct utimbuf *)0)->modtime, time_t: 1, default: 0), "utimbuf field types");
_Static_assert(offsetof(struct utimbuf, actime) == 0 && offsetof(struct utimbuf, modtime) == sizeof(time_t)
	&& sizeof(struct utimbuf) == 2 * sizeof(time_t), "utimbuf layout");

// Create the regular file in the isolated project's working directory.
static inline bool fixture_create_file(const char *path)
{
	FILE *file = fopen(path, "wb");
	return file != NULL && fclose(file) == 0;
}

// Read the native clock immediately before or after the nullable call.
static inline time_t fixture_current_time(void)
{
	return time(NULL);
}

// Read metadata without touching the access time.
static inline bool fixture_timestamp_range(const char *path, time_t first_access, time_t last_access,
	time_t first_modification, time_t last_modification)
{
	struct stat info;
	return first_access != (time_t)-1 && last_access != (time_t)-1
		&& first_modification != (time_t)-1 && last_modification != (time_t)-1
		&& stat(path, &info) == 0
		&& first_access <= info.st_atime && info.st_atime <= last_access
		&& first_modification <= info.st_mtime && info.st_mtime <= last_modification;
}

// Filesystem and process clocks may cross a second boundary at different instants.
static inline bool fixture_current_timestamp_range(const char *path, time_t before, time_t after)
{
	struct stat info;
	return before != (time_t)-1 && after != (time_t)-1 && before <= after
		&& stat(path, &info) == 0
		&& difftime(info.st_atime, before) >= -1.0 && difftime(info.st_atime, after) <= 1.0
		&& difftime(info.st_mtime, before) >= -1.0 && difftime(info.st_mtime, after) <= 1.0;
}

#endif
