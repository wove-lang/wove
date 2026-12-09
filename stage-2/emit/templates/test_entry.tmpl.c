// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

@entry-begin@
#include <stdio.h>
#include <string.h>

// List prepared bytes or dispatch one checked test in this child process.
int main(int argc, char **argv) {
	static const unsigned char wvrt_inventory[] = {@inventory@0};
	if (argc != 2) { return 2; }
	// Native I/O preserves the complete inventory prepared by the Wove emitter.
	if (strcmp(argv[1], "--list") == 0) {
		size_t length = sizeof(wvrt_inventory) - 1;
		return fwrite(wvrt_inventory, 1, length, stdout) != length ||
			fflush(stdout) == EOF || ferror(stdout);
	}
@dispatch-begin@
	// Bind this canonical selection directly to its checked function.
	if (strcmp(argv[1], "@selection@") == 0) {
		@function@();
		return 0;
	}
@dispatch-end@
	return 2;
}
