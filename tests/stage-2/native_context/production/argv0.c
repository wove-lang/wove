// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/uio.h>
#include <unistd.h>

// Record the native argv[0] before forwarding the unchanged vector to the manifest-selected tool.
int main(int argc, char **argv) {
	const char *next = getenv("WOVE_PRODUCTION_FORWARD");
	const char *log = getenv("WOVE_PRODUCTION_ARGV_LOG");
	if (argc < 1 || next == NULL || log == NULL) {
		return 125;
	}
	int file = open(log, O_WRONLY | O_CREAT | O_APPEND, 0600);
	if (file < 0) {
		return 125;
	}
	struct iovec row[2] = {{argv[0], strlen(argv[0])}, {"\n", 1}};
	ssize_t length = writev(file, row, 2);
	int closed = close(file);
	if (length < 0 || (size_t)length != strlen(argv[0]) + 1 || closed != 0) {
		return 125;
	}
	execv(next, argv);
	return 126;
}
