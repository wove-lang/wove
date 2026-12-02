/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#ifndef WOVE_FILE_WRITE_FIXTURE_H
#define WOVE_FILE_WRITE_FIXTURE_H
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

struct fixture_trace { size_t requested; ssize_t returned; int error; };
struct fixture_snapshot {
	int success, opens, writes, closes, removes, flags, bad, present, alive, error;
	size_t length;
	unsigned char bytes[256];
	struct fixture_trace trace[128];
};
static struct fixture_snapshot fixture_state, fixture_expected;
static int fixture_mode, fixture_fd, fixture_private;
static size_t fixture_length, fixture_progress;
static const unsigned char *fixture_first;

/* Derive independent binary input, including zero and high-bit bytes. */
static inline unsigned char fixture_byte(size_t index) {
	return (unsigned char)(index * 17 + 3);
}

/* Observe the authored open flags while retaining ordinary exclusive acquisition. */
static inline int fixture_open(const char *path, int flags, ...) {
	va_list arguments;
	mode_t mode = 0;
	/* The production exclusive-create call carries one promoted permission argument. */
	if (flags & O_CREAT) {
		va_start(arguments, flags);
		mode = (mode_t)va_arg(arguments, int);
		va_end(arguments);
	}
	++fixture_state.opens;
	fixture_state.flags = flags;
	if (fixture_mode == 12) { errno = EACCES; return -1; }
	fixture_fd = open(path, flags, mode);
	return fixture_fd;
}

/* Inject one native result without advancing or touching bytes on a failure. */
static inline ssize_t fixture_write(int fd, const void *input, size_t count) {
	int call = fixture_state.writes++;
	const unsigned char *bytes = input;
	if (call >= 128) { fixture_state.bad = 1; errno = EIO; return -1; }
	if (!fixture_first) fixture_first = bytes;
	if (count != fixture_length - fixture_progress || count > INT32_MAX ||
		bytes != fixture_first + fixture_progress) fixture_state.bad = 1;
	ssize_t result;
	/* Faults before and after a short write must leave the cursor unchanged. */
	if ((fixture_mode == 2 && call == 0) || (fixture_mode == 3 && call == 1) ||
		(fixture_mode == 8 && call < 2)) { errno = EINTR; result = -1; }
	else if ((fixture_mode == 4 && call == 0) || (fixture_mode == 5 && call == 1) ||
		fixture_mode == 14) { errno = EINTR; result = 0; }
	else if ((fixture_mode == 6 && call == 0) || (fixture_mode == 7 && call == 1)) {
		errno = EIO; result = -1;
	}
	else if (fixture_mode == 9) { errno = EINTR; result = (ssize_t)count + 1; }
	else if (fixture_mode == 10) { errno = EINTR; result = -2; }
	else {
		size_t amount = fixture_mode >= 1 && fixture_mode <= 8 && count > 7 ? 7 : count;
		/* Check exactly the bytes actually offered to the real native write. */
		for (size_t i = 0; i < amount; ++i) {
			if (bytes[i] != fixture_byte(fixture_progress + i)) fixture_state.bad = 1;
		}
		result = write(fd, bytes, amount);
		if (result > 0) fixture_progress += (size_t)result;
	}
	fixture_state.trace[call].requested = count;
	fixture_state.trace[call].returned = result;
	fixture_state.trace[call].error = errno;
	return result;
}

/* Close the real descriptor exactly once, optionally reporting a permanent failure. */
static inline int fixture_close(int fd) {
	++fixture_state.closes;
	int status = close(fd);
	if (fixture_mode == 11 || fixture_mode == 13) { errno = EIO; return -1; }
	if (fixture_mode == 16) { errno = EINTR; return -1; }
	return status;
}

/* Retain cleanup effects even when unlink itself reports failure. */
static inline int fixture_unlink(const char *path) {
	++fixture_state.removes;
	int status = unlink(path);
	if (fixture_mode == 13 || fixture_mode == 14) { errno = EACCES; return -1; }
	return status;
}

/* Reset only test-owned files and descriptors before either implementation runs. */
static inline int fixture_begin(int mode, size_t length, int private_file) {
	unlink("output.dat");
	memset(&fixture_state, 0, sizeof(fixture_state));
	fixture_mode = mode;
	fixture_length = length;
	fixture_private = private_file;
	fixture_progress = 0;
	fixture_first = NULL;
	fixture_fd = -1;
	/* A preexisting target must survive the exclusive-create failure unchanged. */
	if (mode == 15) {
		int fd = open("output.dat", O_WRONLY | O_CREAT | O_EXCL, 0600);
		if (fd < 0) return 0;
		if (write(fd, "keep", 4) != 4) { close(fd); return 0; }
		if (close(fd) != 0) return 0;
	}
	/* Direct write_all callers already own the descriptor before the call. */
	if (!private_file) {
		fixture_fd = open("output.dat", O_WRONLY | O_CREAT | O_TRUNC, 0600);
		if (fixture_fd < 0) return 0;
	}
	errno = 0;
	return 1;
}

/* Save exact native streams, errno and ownership before common test cleanup. */
static inline struct fixture_snapshot fixture_finish(int success) {
	fixture_state.success = success;
	fixture_state.error = errno;
	fixture_state.alive = fixture_fd >= 0 && fcntl(fixture_fd, F_GETFD) >= 0;
	int reader = open("output.dat", O_RDONLY);
	fixture_state.present = reader >= 0;
	if (reader >= 0) {
		ssize_t count = read(reader, fixture_state.bytes, sizeof(fixture_state.bytes));
		if (count < 0) fixture_state.bad = 1;
		else fixture_state.length = (size_t)count;
		if (close(reader) != 0) fixture_state.bad = 1;
	}
	/* Only direct write_all leaves descriptor ownership with the test caller. */
	if (fixture_state.alive) {
		if (fixture_private) fixture_state.bad = 1;
		close(fixture_fd);
	}
	else if (!fixture_private) fixture_state.bad = 1;
	unlink("output.dat");
	return fixture_state;
}

/* Run an independent native loop and publication sequence against identical injected I/O. */
static inline int32_t fixture_prepare(int32_t mode, uint32_t length, int32_t private_file) {
	unsigned char bytes[256];
	if (length > sizeof(bytes) || !fixture_begin(mode, length, private_file)) return 0;
	/* Use ordinary C byte indexing as the independent input oracle. */
	for (uint32_t i = 0; i < length; ++i) bytes[i] = fixture_byte(i);
	int fd = private_file ? fixture_open("output.dat", O_CREAT | O_EXCL | O_WRONLY | O_CLOEXEC, 0600) : fixture_fd;
	int success = fd >= 0;
	size_t offset = 0;
	/* Native errno is consulted only for the exact POSIX failure result. */
	while (success && offset < length) {
		size_t count = length - offset;
		if (count > INT32_MAX) count = INT32_MAX;
		ssize_t result = fixture_write(fd, bytes + offset, count);
		if (result > 0 && (size_t)result <= count) offset += (size_t)result;
		else if (result != -1 || errno != EINTR) success = 0;
	}
	/* Failed exclusive acquisition owns no descriptor or target cleanup. */
	if (private_file && fd >= 0) {
		int closed = fixture_close(fd);
		if (!success || closed != 0) { fixture_unlink("output.dat"); success = 0; }
	}
	fixture_expected = fixture_finish(success);
	if (fixture_expected.bad) return 0;
	return fixture_begin(mode, length, private_file);
}

/* Expose the descriptor owned by a direct-call test, never a forged backing extent. */
static inline int32_t fixture_descriptor(void) { return fixture_fd; }

/* Compare all initialized native observations and exact file bytes, then retire the test file. */
static inline int32_t fixture_matches(int32_t success) {
	struct fixture_snapshot observed = fixture_finish(success);
	const struct fixture_snapshot *expected = &fixture_expected;
	if (observed.bad || observed.success != expected->success || observed.opens != expected->opens ||
		observed.writes != expected->writes || observed.closes != expected->closes ||
		observed.removes != expected->removes || observed.flags != expected->flags ||
		observed.present != expected->present || observed.alive != expected->alive ||
		observed.error != expected->error || observed.length != expected->length ||
		memcmp(observed.bytes, expected->bytes, sizeof(observed.bytes)) != 0) return 0;
	/* Compare typed trace fields rather than C object padding or absolute pointer addresses. */
	for (int i = 0; i < observed.writes; ++i) {
		if (observed.trace[i].requested != expected->trace[i].requested ||
			observed.trace[i].returned != expected->trace[i].returned ||
			observed.trace[i].error != expected->trace[i].error) return 0;
	}
	return 1;
}

/* Report whether the actual native result domain includes counts beyond signed 32 bits. */
static inline int32_t fixture_wide_results(void) {
#if SSIZE_MAX > INT32_MAX
	return 1;
#else
	return 0;
#endif
}

/* Supply real native scalar values for arithmetic tests without manufacturing a byte view. */
static inline ssize_t fixture_large_result(int32_t which) {
#if SSIZE_MAX > INT32_MAX
	if (which == 0) return (ssize_t)INT32_MAX + 1;
	if (which == 1) return (ssize_t)UINT32_MAX + 1;
	return SSIZE_MAX;
#else
	(void)which;
	return SSIZE_MAX;
#endif
}

/* Vary signed native operands independently of the logical unsigned endpoint table. */
static inline ssize_t fixture_progress_amount(int32_t which) {
	if (which == 0) return -1;
	if (which == 1) return 0;
	if (which == 2) return 1;
	if (which == 3) return 7;
	if (which == 4) return INT32_MAX;
	if (which == 7) return -SSIZE_MAX - 1;
	return fixture_large_result(which - 5);
}

/* Compute the progress oracle in wider arithmetic rather than unsigned subtraction/addition. */
static inline int32_t fixture_progress_matches(uint32_t offset, uint32_t request, ssize_t amount,
	int32_t known, uint32_t value) {
	uint64_t request_end = (uint64_t)offset + request;
	int valid = request <= INT32_MAX && request_end <= UINT32_MAX &&
		amount > 0 && (uint64_t)amount <= request;
	uint64_t next = valid ? (uint64_t)offset + (uint64_t)amount : 0;
	return known == valid && (!valid || value == next);
}

#define open fixture_open
#define write fixture_write
#define close fixture_close
#define unlink fixture_unlink
#endif
