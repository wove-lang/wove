// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>

// Append a single real image lifecycle event in the fixture-owned working directory.
static void record(char event) {
 int file = open("loader.events", O_WRONLY | O_CREAT | O_APPEND, 0600);
 if (file < 0) { abort(); }
 if (write(file, &event, 1) != 1) { abort(); }
 if (close(file) != 0) { abort(); }
}

// Observe the native loader's successful acquisition of this otherwise unlinked image.
__attribute__((constructor)) static void loaded(void) { record('L'); }

// Observe the native loader's last reference release, independently of Wove emission.
__attribute__((destructor)) static void unloaded(void) { record('U'); }
