// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#define _POSIX_C_SOURCE 200809L
#undef main
#undef read
#undef close
#undef pipe2
#undef open
#undef posix_spawnp
#undef waitpid
#undef NDEBUG
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <Availability.h>
#endif

int wove_outcomes_fixture(int argc, char **argv);
static int scenario;

// Fail the FIFO fallback at its open boundary on targets without pipe2.
int wove_outcomes_open(const char *path, int flags, ...) {
	if (scenario == 2) { errno = EMFILE; return -1; }
	return open(path, flags);
}

// Force descriptor setup failure without changing normal kernel pipe behavior.
int wove_outcomes_pipe2(int descriptors[2], int flags) {
	if (scenario == 2) { errno = EMFILE; return -1; }
#if defined(__linux__)
	return pipe2(descriptors, flags);
#elif defined(__APPLE__) && defined(__MAC_27_0) && defined(__clang__)
	if (__builtin_available(macOS 27, *)) { return pipe2(descriptors, flags); }
#endif
	(void)descriptors;
	(void)flags;
	errno = ENOSYS;
	return -1;
}

// Fail exactly the launch boundary, leaving descriptor cleanup with the capture owner.
int wove_outcomes_spawnp(pid_t *pid, const char *path, const posix_spawn_file_actions_t *actions,
		const posix_spawnattr_t *attributes, char *const arguments[], char *const environment[]) {
	if (scenario == 3) { return ENOENT; }
	return posix_spawnp(pid, path, actions, attributes, arguments, environment);
}

// A failed read has no bytes, but the independent child still exits normally.
ssize_t wove_outcomes_read(int fd, void *bytes, size_t size) {
	if (scenario == 4 || scenario == 7) { errno = EIO; return -1; }
	return read(fd, bytes, size);
}

// Closing the actual endpoint first avoids leaking a writer while reporting an I/O failure.
int wove_outcomes_close(int fd) {
	const int result = close(fd);
	if (scenario == 6) { errno = EIO; return -1; }
	return result;
}

// Reap the actual child before simulating a wait failure so every fixture remains leak-free.
pid_t wove_outcomes_waitpid(pid_t pid, int *status, int flags) {
	const pid_t result = waitpid(pid, status, flags);
	if ((scenario == 5 || scenario == 7) && result == pid) { errno = ECHILD; return -1; }
	return result;
}

// Compare each typed outcome and prove no child remains after any injected failure.
static void verify(int selected, char *error, char *status, char *valid, char *child, char *invalid) {
	scenario = selected;
	char *arguments[] = {"outcomes", error, status, valid, child, invalid, NULL};
	const int actual = wove_outcomes_fixture(6, arguments);
	if (actual != 42) { fprintf(stderr, "scenario %d returned %d\n", selected, actual); }
	assert(actual == 42);
	int unused;
	errno = 0;
	assert(waitpid(-1, &unused, WNOHANG) == -1 && errno == ECHILD);
}

// Keep ordinary child failure distinct from packing, setup, launch, capture, and wait errors.
int main(void) {
	verify(0, "0", "7", "1", "7", "0");
	verify(1, "1", "-1", "0", "-1", "1");
	verify(2, "2", "-1", "0", "-1", "0");
	verify(3, "3", "-1", "0", "-1", "0");
	verify(4, "4", "-1", "1", "7", "0");
	verify(5, "5", "-1", "0", "-1", "0");
	verify(6, "4", "-1", "1", "7", "0");
	verify(7, "4", "-1", "0", "-1", "0");
	return 0;
}
