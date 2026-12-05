/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "oracle.h"
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <unistd.h>

static const char *files[2] = {"filetime-actual", "filetime-reference"};
static const char *links[2] = {"filetime-link", "filetime-reference-link"};
static int descriptors[2] = {-1, -1};
static bool owned_files[2], owned_links[2];
static struct stat before_files[2], before_links[2];
static struct timeval before_now;

/* Close/unlink only resources actually created by this fixture, including partial setup. */
int fixture_cleanup(void)
{
	int ok = 1;
	/* Each descriptor and pathname has one independently tracked owner. */
	for (int i = 0; i < 2; ++i) {
		/* Failed setup never grants ownership of a pre-existing entry. */
		if (descriptors[i] >= 0) {
			if (close(descriptors[i]) != 0) ok = 0;
			descriptors[i] = -1;
		}
		/* Links precede their targets during the common cleanup path. */
		if (owned_links[i]) {
			if (unlink(links[i]) != 0) ok = 0;
			owned_links[i] = false;
		}
		/* The target is removed only after its successful exclusive creation. */
		if (owned_files[i]) {
			if (unlink(files[i]) != 0) ok = 0;
			owned_files[i] = false;
		}
	}
	return ok;
}

/* Create independent actual/reference files and relative symlinks in the isolated project. */
int fixture_open(void)
{
	/* Both ordinary and early executions must begin with fresh owned resources. */
	for (int i = 0; i < 2; ++i) {
		descriptors[i] = open(files[i], O_CREAT | O_EXCL | O_RDWR, 0600);
		/* A partial acquisition is released before returning failure. */
		if (descriptors[i] < 0) {
			fixture_cleanup();
			return -1;
		}
		owned_files[i] = true;
		/* Never replace an entry not created by this invocation. */
		if (symlink(files[i], links[i]) != 0) {
			fixture_cleanup();
			return -1;
		}
		owned_links[i] = true;
	}
	return descriptors[0];
}

/* Read the target's actual native nanosecond field without assuming timeval/stat layout equality. */
static struct timespec access_stamp(const struct stat *value)
{
#if defined(__APPLE__)
	return value->st_atimespec;
#else
	return value->st_atim;
#endif
}

/* Read the native modification field under the selected platform's spelling. */
static struct timespec modification_stamp(const struct stat *value)
{
#if defined(__APPLE__)
	return value->st_mtimespec;
#else
	return value->st_mtim;
#endif
}

/* Compare complete native access/modification timestamps, including filesystem precision. */
static int same_stamps(const struct stat *left, const struct stat *right)
{
	const struct timespec a = access_stamp(left), b = access_stamp(right);
	const struct timespec c = modification_stamp(left), d = modification_stamp(right);
	return a.tv_sec == b.tv_sec && a.tv_nsec == b.tv_nsec
		&& c.tv_sec == d.tv_sec && c.tv_nsec == d.tv_nsec;
}

/* Establish distinct target/link sentinels, snapshot them, then seed errno immediately before Wove's call. */
int fixture_prepare(int kind, int flavor)
{
	(void)kind;
	(void)flavor;
	const struct timeval file_times[2] = {{1500000000, 111111}, {1500000100, 222222}};
	const struct timeval link_times[2] = {{1500000200, 333333}, {1500000300, 444444}};
	/* Actual and reference begin from identical native state. */
	for (int i = 0; i < 2; ++i) {
		/* Preserve genuine setup failure rather than testing an uninitialized snapshot. */
		if (utimes(files[i], file_times) != 0 || lutimes(links[i], link_times) != 0
			|| stat(files[i], &before_files[i]) != 0 || lstat(links[i], &before_links[i]) != 0) return 0;
	}
	if (gettimeofday(&before_now, NULL) != 0) return 0;
	errno = EDOM;
	return 1;
}

/* Execute the independent native operation against the reference resource or the same invalid input. */
static int reference_call(int kind, const struct timeval *values)
{
	if (kind == 0) return utimes(links[1], values);
	if (kind == 1) return futimes(descriptors[1], values);
	if (kind == 2) return lutimes(links[1], values);
	if (kind == 3) return utimes("missing-parent/filetime", values);
	if (kind == 4) return futimes(-1, values);
	return lutimes("missing-parent/filetime", values);
}

/* Compare a single complete native timestamp without inspecting its object representation. */
static int same_stamp(struct timespec left, struct timespec right)
{
	return left.tv_sec == right.tv_sec && left.tv_nsec == right.tv_nsec;
}

/* Bound a kernel clock timestamp by observations made around the actual call. */
static int observed_stamp(struct timespec value, const struct timeval *after)
{
	const time_t low = before_now.tv_sec < after->tv_sec ? before_now.tv_sec : after->tv_sec;
	const time_t high = before_now.tv_sec > after->tv_sec ? before_now.tv_sec : after->tv_sec;
	return value.tv_sec >= low - 1 && value.tv_sec <= high + 1;
}

/* The null form changes both timestamps within observed native clock bounds. */
static int current_stamps(const struct stat *value, const struct timeval *after)
{
	return observed_stamp(access_stamp(value), after)
		&& observed_stamp(modification_stamp(value), after);
}

/* Following a symlink can update its access time during pathname lookup, as the C control decides. */
static int followed_link_matches(const struct stat *actual, const struct stat *reference,
	const struct timeval *after)
{
	/* utimes must leave the link modification time untouched in both executions. */
	if (!same_stamp(modification_stamp(actual), modification_stamp(&before_links[0]))
		|| !same_stamp(modification_stamp(reference), modification_stamp(&before_links[1]))) return 0;
	/* Mount policy can preserve access time or refresh it while resolving the link. */
	if (same_stamp(access_stamp(reference), access_stamp(&before_links[1])))
		return same_stamp(access_stamp(actual), access_stamp(&before_links[0]));
	return observed_stamp(access_stamp(actual), after);
}

/* Preserve raw status/errno, successful effects, failed-input preservation and link-versus-target identity. */
int fixture_compare(int kind, int flavor, int actual)
{
	const int actual_errno = errno;
	struct timeval after;
	if (gettimeofday(&after, NULL) != 0) return 0;
	struct timeval values[2] = {{1700000000, 123456}, {1700000100, 789012}};
	if (flavor == 2) values[1].tv_usec = 1000000;
	errno = EDOM;
	const int expected = reference_call(kind, flavor == 1 ? NULL : values);
	const int expected_errno = errno;
	if (actual != expected || actual_errno != expected_errno) return 0;
	if ((kind < 3 && flavor != 2 && actual != 0) || (kind >= 3 && actual != -1)) return 0;
	struct stat actual_file, actual_link, reference_file, reference_link;
	/* Observe both directory entries without following the symlink during its own check. */
	if (stat(files[0], &actual_file) != 0 || lstat(links[0], &actual_link) != 0
		|| stat(files[1], &reference_file) != 0 || lstat(links[1], &reference_link) != 0) return 0;
	/* Failed native operations leave both owned timestamp sentinels unchanged. */
	if (actual != 0) return same_stamps(&actual_file, &before_files[0])
		&& (kind == 0 ? followed_link_matches(&actual_link, &reference_link, &after)
			: same_stamps(&actual_link, &before_links[0]));
	const struct stat *changed = kind == 2 ? &actual_link : &actual_file;
	const struct stat *control = kind == 2 ? &reference_link : &reference_file;
	/* Explicit values retain native normalization or rejection and filesystem precision. */
	if (flavor != 1 && !same_stamps(changed, control)) return 0;
	if (flavor == 1 && !current_stamps(changed, &after)) return 0;
	/* lutimes leaves the target unchanged; descriptor calls never traverse the link. */
	if (kind == 2) return same_stamps(&actual_file, &before_files[0]);
	if (kind == 0) return followed_link_matches(&actual_link, &reference_link, &after);
	return same_stamps(&actual_link, &before_links[0]);
}

/* Native input-only calls must preserve all three caller records, including the unused tail. */
int fixture_inputs(const struct timeval values[3], int flavor)
{
	return values[0].tv_sec == 1700000000 && values[0].tv_usec == 123456
		&& values[1].tv_sec == 1700000100 && values[1].tv_usec == (flavor == 2 ? 1000000 : 789012)
		&& values[2].tv_sec == -10 && values[2].tv_usec == 7;
}
