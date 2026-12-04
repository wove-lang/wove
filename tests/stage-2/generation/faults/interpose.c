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

static int write_failed;
static int unlink_failed;
static int output_descriptor = -1;
static char output_path[PATH_MAX];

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

// Select the source identity recorded from this fixture's validated baseline inventory.
static int selected_source(const char *path) {
	const char *record = getenv("WOVE_STAGE_SELECTED_SOURCE");
	if (!record || !selected_stage(path)) return 0;
	FILE *input = fopen(record, "rb");
	if (!input) return 0;
	char name[NAME_MAX + 1];
	size_t length = fread(name, 1, sizeof name, input);
	int extra = fgetc(input);
	fclose(input);
	if (!length || length >= sizeof name || extra != EOF || memchr(name, 0, length)) return 0;
	name[length] = 0;
	return selected(path, name);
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

// Track the exclusive file creation used by module staging before its first write.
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
	// Each scenario selects one real staged artifact without examining its contents.
	int chosen = (requested("header-write") && selected(path, "wove_runtime.h"))
		|| ((requested("reference-write") || requested("reference-remove")) && selected(path, "modules.json"))
		|| (requested("unit-discard") && selected_source(path));
	// Only exclusive creation in the direct compiler child can arm the write failure.
	if (descriptor >= 0 && (flags & O_EXCL) && chosen) {
		output_descriptor = descriptor;
		snprintf(output_path, sizeof output_path, "%s", path);
	}
	return descriptor;
}

// Make generation terminal before its first byte, leaving a real incomplete file to discard.
static ssize_t fault_write(int descriptor, const void *bytes, size_t count) {
	// The descriptor was selected from a path in this compiler's reserved stage.
	if (!write_failed && output_descriptor >= 0 && descriptor == output_descriptor) {
		write_failed = 1;
		event("write", output_path);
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
	int chosen = (requested("reference-remove") || requested("unit-discard"))
		&& write_failed && strcmp(path, output_path) == 0;
	// Both discard scenarios retain their original terminal write failure.
	if (!unlink_failed && chosen) {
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
// Keep the ordinary native unlink signature.
int unlink(const char *path) { return fault_unlink(path); }
// Keep the ordinary native write signature.
ssize_t write(int descriptor, const void *bytes, size_t count) { return fault_write(descriptor, bytes, count); }
#endif
