// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "oracle.h"

// Check the current-time boundary without depending on when the test is scheduled.
static bool check_current_range(const char *path, time_t access, time_t modification,
	time_t before, time_t after, bool expected)
{
	const struct utimbuf timestamps = {access, modification};
	return utime(path, &timestamps) == 0
		&& fixture_current_timestamp_range(path, before, after) == expected;
}

// Admit only the neighboring second while keeping explicit timestamp checks exact.
int main(int argc, char **argv)
{
	if (argc != 2)
		return 1;
	const char *path = argv[1];
	const time_t base = 1700000000;
	if (!fixture_create_file(path))
		return 1;
	if (!check_current_range(path, base, base, base, base, true)
		|| !check_current_range(path, base - 1, base + 1, base, base, true)
		|| !check_current_range(path, base - 1, base + 3, base, base + 2, true))
		return 2;
	if (!check_current_range(path, base - 2, base, base, base, false)
		|| !check_current_range(path, base, base - 2, base, base, false)
		|| !check_current_range(path, base + 2, base, base, base, false)
		|| !check_current_range(path, base, base + 2, base, base, false))
		return 3;
	if (!check_current_range(path, base, base, (time_t)-1, base, false)
		|| !check_current_range(path, base, base, base, (time_t)-1, false)
		|| !check_current_range(path, base, base, base + 1, base, false)
		|| fixture_current_timestamp_range("missing-directory/utime-oracle-target", base, base))
		return 4;
	if (!check_current_range(path, base - 1, base + 1, base, base, true)
		|| fixture_timestamp_range(path, base, base, base, base)
		|| !fixture_timestamp_range(path, base - 1, base - 1, base + 1, base + 1))
		return 5;
	return remove(path) == 0 ? 0 : 6;
}
