// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TEST_FILE_SEALS_H
#define WOVE_TEST_FILE_SEALS_H

#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct fixture_seals_context {
	int fd[2][4];
	void *mapping[2];
} fixture_seals_context;

static int fixture_live;
static int fixture_drops;
static int fixture_closes;
static int fixture_maps;
static int fixture_unmaps;
static int fixture_bad_cleanup;

// Release only this context's mappings and descriptors, checking each resource exactly once.
static inline void fixture_drop(fixture_seals_context *context) {
	if (!context) return;
	for (int side = 0; side < 2; ++side) {
		if (context->mapping[side] != MAP_FAILED) {
			if (munmap(context->mapping[side], 8) != 0) ++fixture_bad_cleanup;
			++fixture_unmaps;
		}
		for (int index = 0; index < 4; ++index) {
			int fd = context->fd[side][index];
			if (fd < 0) continue;
			if (close(fd) != 0) ++fixture_bad_cleanup;
			++fixture_closes;
			errno = 0;
			if (fcntl(fd, F_GETFD) != -1 || errno != EBADF) ++fixture_bad_cleanup;
		}
	}
	--fixture_live;
	++fixture_drops;
	free(context);
}

// Create two independent anonymous files, each with a duplicate, read-only view and unsupported descriptor.
static inline fixture_seals_context *fixture_new(int fail_after_first) {
	fixture_seals_context *context = calloc(1, sizeof *context);
	if (!context) return NULL;
	++fixture_live;
	for (int side = 0; side < 2; ++side) {
		context->mapping[side] = MAP_FAILED;
		for (int index = 0; index < 4; ++index) context->fd[side][index] = -1;
	}
	for (int side = 0; side < 2; ++side) {
		int *fd = context->fd[side];
		fd[0] = memfd_create("wove-private-seals", MFD_CLOEXEC | MFD_ALLOW_SEALING);
		if (fd[0] < 0) { fixture_drop(context); return NULL; }
		fd[1] = fcntl(fd[0], F_DUPFD_CLOEXEC, 0);
		char path[64];
		int length = snprintf(path, sizeof path, "/proc/self/fd/%d", fd[0]);
		if (length < 0 || (size_t)length >= sizeof path) { fixture_drop(context); return NULL; }
		fd[2] = open(path, O_RDONLY | O_CLOEXEC);
		fd[3] = open("/dev/null", O_RDWR | O_CLOEXEC);
		if (fd[1] < 0 || fd[2] < 0 || fd[3] < 0 || ftruncate(fd[0], 8) != 0
			|| pwrite(fd[0], "abcdefgh", 8, 0) != 8) { fixture_drop(context); return NULL; }
		if (!side && fail_after_first) { fixture_drop(context); return NULL; }
	}
	return context;
}

// Expose the Wove side's borrowed descriptor, leaving ownership in the context.
static inline int fixture_fd(fixture_seals_context *context, int kind) {
	return kind < 0 ? -1 : context->fd[0][kind];
}

// Observe the selected header's own mask values without substituting target-specific numbers.
static inline bool fixture_masks(int grow, int shrink, int write_seal, int seal) {
	return grow == F_SEAL_GROW && shrink == F_SEAL_SHRINK
		&& write_seal == F_SEAL_WRITE && seal == F_SEAL_SEAL;
}

// Compare each Wove query with the independent native inode, including unchanged success errno.
static inline bool fixture_query(fixture_seals_context *context, int kind, int actual, int saved_errno) {
	int fd = kind < 0 ? -1 : context->fd[1][kind];
	errno = ERANGE;
	int expected = fcntl(fd, F_GET_SEALS);
	int native_errno = errno;
	return actual == expected && saved_errno == native_errno
		&& ((kind < 0 || kind == 3) ? expected == -1 : expected >= 0);
}

// Apply the same exact mask only to the reference inode; Wove must perform the actual operation itself.
static inline bool fixture_add(fixture_seals_context *context, int kind, int mask, int actual, int saved_errno) {
	int fd = kind < 0 ? -1 : context->fd[1][kind];
	errno = ERANGE;
	int expected = fcntl(fd, F_ADD_SEALS, mask);
	int native_errno = errno;
	return actual == expected && saved_errno == native_errno;
}

// Own writable shared mappings on both files so the write-seal conflict has a real native lifetime.
static inline bool fixture_mapping(fixture_seals_context *context, bool enable) {
	for (int side = 0; side < 2; ++side) {
		if (enable) {
			if (context->mapping[side] != MAP_FAILED) return false;
			void *value = mmap(NULL, 8, PROT_READ | PROT_WRITE, MAP_SHARED, context->fd[side][0], 0);
			if (value == MAP_FAILED) return false;
			context->mapping[side] = value;
			++fixture_maps;
		} else {
			if (context->mapping[side] == MAP_FAILED || munmap(context->mapping[side], 8) != 0) return false;
			context->mapping[side] = MAP_FAILED;
			++fixture_unmaps;
		}
	}
	return true;
}

// Observe native size and write enforcement while preserving readable file bytes and both reference states.
static inline bool fixture_effects(fixture_seals_context *context, int phase) {
	int write_status[2];
	int write_errno[2];
	for (int side = 0; side < 2; ++side) {
		int fd = context->fd[side][0];
		struct stat status;
		char bytes[8];
		if (fstat(fd, &status) != 0 || status.st_size != 8
			|| pread(fd, bytes, 8, 0) != 8 || memcmp(bytes, "abcdefgh", 8) != 0) return false;
		errno = ERANGE;
		if (ftruncate(fd, 16) != -1 || errno != EPERM) return false;
		if (phase >= 2) {
			errno = ERANGE;
			if (ftruncate(fd, 4) != -1 || errno != EPERM) return false;
		}
		errno = ERANGE;
		write_status[side] = (int)pwrite(fd, "Z", 1, 0);
		write_errno[side] = errno;
		if (phase >= 3) {
			if (write_status[side] != -1 || write_errno[side] != EPERM) return false;
		} else {
			char observed;
			if (write_status[side] != 1 || pread(fd, &observed, 1, 0) != 1 || observed != 'Z'
				|| pwrite(fd, "a", 1, 0) != 1) return false;
		}
		if (fstat(fd, &status) != 0 || status.st_size != 8
			|| pread(fd, bytes, 8, 0) != 8 || memcmp(bytes, "abcdefgh", 8) != 0) return false;
	}
	return write_status[0] == write_status[1] && write_errno[0] == write_errno[1];
}

// Account for forced partial setup, ordinary return and early return without touching unrelated resources.
static inline bool fixture_clean(int drops, int closes, int mappings) {
	return fixture_live == 0 && fixture_drops == drops && fixture_closes == closes
		&& fixture_maps == mappings && fixture_unmaps == mappings && fixture_bad_cleanup == 0;
}
#endif
