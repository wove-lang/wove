// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int fired;
static int reference_ready;
static int units_ready;

// Restrict faults to the compiler launched directly by this harness, inside its reserved private stage.
static int selected(const char *path, const char *name) {
	const char *parent = getenv("WOVE_STAGE_HARNESS");
	const char *base = strrchr(path, '/');
	return parent && getppid() == (pid_t)strtol(parent, NULL, 10)
		&& strstr(path, "/.wovec-bin.") && base && strcmp(base + 1, name) == 0;
}

// Retain an actual intercepted operation without changing the compiler's stdout or stderr.
static void event(const char *kind, const char *operation, const char *path) {
	const char *log = getenv("WOVE_STAGE_FAULT_LOG");
	int descriptor = log ? open(log, O_WRONLY | O_CREAT | O_APPEND, 0600) : -1;
	if (descriptor >= 0) {
		dprintf(descriptor, "%s\t%s\t%s\n", kind, operation, path);
		close(descriptor);
	}
}

// Fail exactly one selected private operation with a permanent native I/O error.
static int fail(const char *mode, const char *operation, const char *path) {
	const char *requested = getenv("WOVE_STAGE_FAULT");
	if (!fired && requested && strcmp(requested, mode) == 0) {
		fired = 1;
		event("fault", operation, path);
		errno = EIO;
		return 1;
	}
	return 0;
}

// A numbered header uses exclusive sibling staging and rename, unlike the earlier include-audit files.
static int fault_rename(const char *from, const char *to) {
	if (selected(to, "program.h") && fail("header-write", "rename", to)) return -1;
	if (selected(to, "main.c") && fail("reference-write", "rename", to)) return -1;
#ifdef __APPLE__
	int status = rename(from, to);
#else
	int (*original)(const char *, const char *) = dlsym(RTLD_NEXT, "rename");
	int status = original(from, to);
#endif
	if (status == 0 && selected(to, "program.h")) {
		units_ready = 1;
		event("ready", "units", to);
	}
	if (status == 0 && selected(to, "main.c")) reference_ready = 1;
	return status;
}

// Dependency-observer and numbered-discard failures remain distinct from recursive unlinkat cleanup.
static int fault_unlink(const char *path) {
	if (reference_ready && selected(path, "main.c") && fail("reference-remove", "unlink", path)) return -1;
	if (units_ready && selected(path, "program.h") && fail("unit-discard", "unlink", path)) return -1;
#ifdef __APPLE__
	return unlink(path);
#else
	int (*original)(const char *) = dlsym(RTLD_NEXT, "unlink");
	return original(path);
#endif
}

#ifdef __APPLE__
// Dyld applies these two image-local replacements before the compiler resolves its libc bridges.
__attribute__((used)) static const struct {
	const void *replacement;
	const void *original;
} replacements[] __attribute__((section("__DATA,__interpose"))) = {
	{(const void *)(uintptr_t)&fault_rename, (const void *)(uintptr_t)&rename},
	{(const void *)(uintptr_t)&fault_unlink, (const void *)(uintptr_t)&unlink}
};
#else
// Linux resolves the same test replacements through the ordinary dynamic preload symbol lookup.
int rename(const char *from, const char *to) { return fault_rename(from, to); }
// Keep the public libc signature while reusing the scoped fault policy.
int unlink(const char *path) { return fault_unlink(path); }
#endif
