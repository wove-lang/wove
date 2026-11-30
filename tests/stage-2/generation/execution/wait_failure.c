/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <errno.h>
#include <stdlib.h>
#include <sys/wait.h>
#ifndef __APPLE__
#include <dlfcn.h>
#endif

static int failed;

/* Reap the real child once, then report a parent-side collection error. */
static pid_t observed_wait(pid_t pid, int *status, int options) {
#ifdef __APPLE__
	pid_t result = waitpid(pid, status, options);
#else
	pid_t (*original)(pid_t, int *, int) = dlsym(RTLD_NEXT, "waitpid");
	pid_t result = original(pid, status, options);
#endif
	/* Only the explicitly selected helper loses one real collection result. */
	if (result > 0 && !failed && getenv("WOVE_EXECUTION_WAIT_FAILURE")) {
		failed = 1;
		errno = EIO;
		return -1;
	}
	return result;
}

#ifdef __APPLE__
__attribute__((used)) static const struct {
	pid_t (*replacement)(pid_t, int *, int);
	pid_t (*original)(pid_t, int *, int);
} replacement __attribute__((section("__DATA,__interpose"))) = {observed_wait, waitpid};
#else
/* Preserve the same controlled collection error through Linux interposition. */
pid_t waitpid(pid_t pid, int *status, int options) {
	return observed_wait(pid, status, options);
}
#endif
