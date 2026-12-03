/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_OWNER_ARRAY_FILE_CONTROL_H
#define WOVE_OWNER_ARRAY_FILE_CONTROL_H
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static int file_control_fds[8];
static uint32_t file_control_count;

/* Record the real descriptor of the bundled File without owning or closing it. */
static inline void file_control_track(FILE *file) {
    if (file == NULL || file_control_count == 8) { abort(); }
    const int fd = fileno(file);
    if (fd < 0) { abort(); }
    file_control_fds[file_control_count++] = fd;
}

/* Check actual close effects after the owning Wove scopes have retired their files. */
static inline int32_t file_control_audit(uint32_t expected) {
    if (file_control_count != expected) { return 1; }
    const int saved_errno = errno;
    /* Query each recorded descriptor only after every relevant owner has left scope. */
    for (uint32_t i = 0; i < file_control_count; ++i) {
        errno = 0;
        if (fcntl(file_control_fds[i], F_GETFD) != -1 || errno != EBADF) { errno = saved_errno; return 2; }
    }
    errno = saved_errno;
    return 42;
}
#endif
