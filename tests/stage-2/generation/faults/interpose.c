// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int rename_failed;
static int write_failed;
static int unlink_failed;
static int canonical_descriptor = -1;
static char canonical_sibling[PATH_MAX];

// Restrict interposition to the direct compiler child and its own reserved project stage.
static int selected_stage(const char *path) {
	const char *parent = getenv("WOVE_STAGE_HARNESS");
	const char *project = getenv("WOVE_STAGE_PROJECT");
	return parent && project && getppid() == (pid_t)strtol(parent, NULL, 10)
		&& strncmp(path, project, strlen(project)) == 0
		&& strncmp(path + strlen(project), "/.wovec-bin.", 12) == 0;
}

// Select a complete private filename without examining any native source bytes.
static int selected(const char *path, const char *name) {
	const char *base = strrchr(path, '/');
	return selected_stage(path) && base && strcmp(base + 1, name) == 0;
}

// Canonical siblings encode six Base62 digits, escaping uppercase digits with underscore and lowercase.
static int selected_sibling(const char *path) {
	const char *base = strrchr(path, '/');
	if (!selected_stage(path) || !base || strncmp(base + 1, "main.c.", 7) != 0) return 0;
	const char *cursor = base + 8;
	int digits = 0;
	// Count logical digits so case-safe escaping does not weaken the selected filename boundary.
	while (*cursor) {
		char byte = *cursor++;
		// An underscore escapes exactly one uppercase Base62 letter.
		if (byte == '_') {
			byte = *cursor++;
			if (byte < 'a' || byte > 'z') return 0;
		} else if (!((byte >= '0' && byte <= '9') || (byte >= 'a' && byte <= 'z'))) return 0;
		++digits;
	}
	return digits == 6;
}

// Keep each intercepted failure in a separate observation file, never in compiler diagnostics.
static void event(const char *operation, const char *path) {
	const char *log = getenv("WOVE_STAGE_FAULT_LOG");
	int descriptor = log ? open(log, O_WRONLY | O_CREAT | O_APPEND, 0600) : -1;
	// The observation file is outside the private stage and cannot trigger the scoped fault.
	if (descriptor >= 0) {
		dprintf(descriptor, "fault\t%s\t%s\n", operation, path);
		close(descriptor);
	}
}

// Match one externally selected scenario while keeping all native paths opaque.
static int requested(const char *name) {
	const char *mode = getenv("WOVE_STAGE_FAULT");
	return mode && strcmp(mode, name) == 0;
}

// A runtime-header rename and canonical rename remain real publication boundaries.
static int fault_rename(const char *from, const char *to) {
	int chosen = (requested("header-write") && selected(to, "wove_runtime.h"))
		|| ((requested("reference-write") || requested("reference-remove")) && selected(to, "main.c"));
	// A failed canonical rename initiates the discard scenario before any native build.
	if (!rename_failed && chosen) {
		rename_failed = 1;
		event("rename", to);
		errno = EIO;
		return -1;
	}
#ifdef __APPLE__
	return rename(from, to);
#else
	int (*original)(const char *, const char *) = dlsym(RTLD_NEXT, "rename");
	return original(from, to);
#endif
}

// Observe the actual canonical sibling descriptor before injecting a partial-write failure.
static int fault_open(const char *path, int flags, ...) {
	mode_t mode = 0;
	int has_mode = flags & O_CREAT;
#ifdef O_TMPFILE
	has_mode = has_mode || (flags & O_TMPFILE) == O_TMPFILE;
#endif
	// Non-creating opens have no mode argument and must never read a missing operand.
	if (has_mode) {
		va_list arguments;
		va_start(arguments, flags);
		mode = (mode_t)va_arg(arguments, unsigned int);
		va_end(arguments);
	}
#ifdef __APPLE__
	int descriptor = open(path, flags, mode);
#else
	int (*original)(const char *, int, ...) = dlsym(RTLD_NEXT, "open");
	int descriptor = original(path, flags, mode);
#endif
	// Only this scenario tracks a descriptor, and only the exclusive private output qualifies.
	if (descriptor >= 0 && requested("unit-discard") && (flags & O_EXCL) && selected_sibling(path)) {
		canonical_descriptor = descriptor;
		snprintf(canonical_sibling, sizeof canonical_sibling, "%s", path);
	}
	return descriptor;
}

// Make canonical generation terminal before its first byte, leaving a real incomplete sibling to discard.
static ssize_t fault_write(int descriptor, const void *bytes, size_t count) {
	// The descriptor was selected from a path in this compiler's reserved stage.
	if (!write_failed && canonical_descriptor >= 0 && descriptor == canonical_descriptor && requested("unit-discard")) {
		write_failed = 1;
		event("write", canonical_sibling);
		errno = EIO;
		return -1;
	}
#ifdef __APPLE__
	return write(descriptor, bytes, count);
#else
	ssize_t (*original)(int, const void *, size_t) = dlsym(RTLD_NEXT, "write");
	return original(descriptor, bytes, count);
#endif
}

// Fail the first explicit discard; the existing descriptor-relative recursive cleanup must recover.
static int fault_unlink(const char *path) {
	int selected = (requested("reference-remove") && rename_failed && selected_sibling(path))
		|| (requested("unit-discard") && write_failed && strcmp(path, canonical_sibling) == 0);
	// Both discard scenarios retain their original terminal write or rename failure.
	if (!unlink_failed && selected) {
		unlink_failed = 1;
		event("unlink", path);
		errno = EIO;
		return -1;
	}
#ifdef __APPLE__
	return unlink(path);
#else
	int (*original)(const char *) = dlsym(RTLD_NEXT, "unlink");
	return original(path);
#endif
}

#ifdef __APPLE__
// Dyld replaces only this image's native filesystem calls in the scoped compiler process.
__attribute__((used)) static const struct {
	const void *replacement;
	const void *original;
} replacements[] __attribute__((section("__DATA,__interpose"))) = {
	{(const void *)(uintptr_t)&fault_rename, (const void *)(uintptr_t)&rename},
	{(const void *)(uintptr_t)&fault_unlink, (const void *)(uintptr_t)&unlink},
	{(const void *)(uintptr_t)&fault_open, (const void *)(uintptr_t)&open},
	{(const void *)(uintptr_t)&fault_write, (const void *)(uintptr_t)&write}
};
#else
// Preserve libc's variadic open contract, including native temporary-file creation modes.
int open(const char *path, int flags, ...) {
	mode_t mode = 0;
	int has_mode = flags & O_CREAT;
#ifdef O_TMPFILE
	has_mode = has_mode || (flags & O_TMPFILE) == O_TMPFILE;
#endif
	// Only creating opens supply a variadic mode operand.
	if (has_mode) {
		va_list arguments;
		va_start(arguments, flags);
		mode = (mode_t)va_arg(arguments, unsigned int);
		va_end(arguments);
	}
	return fault_open(path, flags, mode);
}
// Keep the ordinary native rename signature.
int rename(const char *from, const char *to) { return fault_rename(from, to); }
// Keep the ordinary native unlink signature.
int unlink(const char *path) { return fault_unlink(path); }
// Keep the ordinary native write signature.
ssize_t write(int descriptor, const void *bytes, size_t count) { return fault_write(descriptor, bytes, count); }
#endif
