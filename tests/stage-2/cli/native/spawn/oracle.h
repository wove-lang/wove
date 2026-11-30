// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_SPAWN_ACTION_ORACLE_H
#define WOVE_SPAWN_ACTION_ORACLE_H

#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#ifndef FIXTURE_KIND
#define FIXTURE_KIND 0
#endif

// Stage distinct child directories so a copied path cannot be confused with its later mutation.
static inline bool fixture_prepare(void)
{
	if (mkdir("a", 0700) && errno != EEXIST) { return false; }
	if (mkdir("b", 0700) && errno != EEXIST) { return false; }
	FILE *marker = fopen("a/marker", "w");
	return marker != NULL && fclose(marker) == 0;
}

// Keep directory actions dependent on a real close-on-exec parent descriptor until spawning.
static inline int fixture_directory(void)
{
	return open("a", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
}

// An inherit action must override CLOEXEC; a closefrom action must close a descriptor without it.
static inline int fixture_descriptor(bool inherit)
{
	return open("/dev/null", O_RDONLY | (inherit ? O_CLOEXEC : 0));
}

// Check that adding or executing an action never steals the parent's descriptor.
static inline bool fixture_open(int descriptor)
{
	return fcntl(descriptor, F_GETFD) != -1;
}

// Close the parent's native handle only after the spawn using its action list has completed.
static inline int fixture_close(int descriptor)
{
	return close(descriptor);
}

// Execute only controlled shell builtins and reap every successfully created child.
static inline int fixture_spawn(const posix_spawn_file_actions_t *actions, int kind, int descriptor)
{
	char command[160];
	if (kind == 0) {
		(void)snprintf(command, sizeof command, "test -f marker && exit 42; exit 1");
	} else if (kind == 1) {
		(void)snprintf(command, sizeof command, "test -e /dev/fd/%d && exit 42; exit 1", descriptor);
	} else {
		(void)snprintf(command, sizeof command,
			"test -e /dev/fd/2 && test ! -e /dev/fd/%d && exit 42; exit 1", descriptor);
	}
	char *arguments[] = {"sh", "-c", command, NULL};
	char *environment[] = {NULL};
	pid_t child;
	int result = posix_spawn(&child, "/bin/sh", actions, NULL, arguments, environment);
	if (result) { return -result; }
	int status;
	pid_t waited;
	do { waited = waitpid(child, &status, 0); } while (waited == -1 && errno == EINTR);
	return waited == child && WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

// Missing directories fail in native spawning, after the action has copied its pathname.
static inline bool fixture_missing(int result)
{
	return result == -ENOENT;
}

// Native file-action APIs reject invalid descriptor arguments without consuming the action owner.
static inline bool fixture_bad_descriptor(int result)
{
	return result == EBADF;
}

// A descriptor closed after action registration is invalid when the later spawn tries to use it.
static inline bool fixture_closed_descriptor(int result)
{
	return result == -EBADF;
}

#endif
