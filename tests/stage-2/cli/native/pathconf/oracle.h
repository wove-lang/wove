// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_PATHCONF_ORACLE_H
#define WOVE_PATHCONF_ORACLE_H
#include <stdbool.h>
#include <stdint.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

static long (*volatile path_reference)(const char *, int) = pathconf;
static long (*volatile descriptor_reference)(int, int) = fpathconf;

/* Compare the selectors with their actual C expressions, retaining each target's values. */
static inline int32_t fixture_selector(uint32_t index) {
    /* The fixture supplies one index for each newly enabled selector and an existing control. */
    switch (index) {
    case 0: return _PC_2_SYMLINKS;
    case 1: return _PC_ALLOC_SIZE_MIN;
    case 2: return _PC_ASYNC_IO;
    case 3: return _PC_FILESIZEBITS;
    case 4: return _PC_PRIO_IO;
    case 5: return _PC_REC_INCR_XFER_SIZE;
    case 6: return _PC_REC_MAX_XFER_SIZE;
    case 7: return _PC_REC_MIN_XFER_SIZE;
    case 8: return _PC_REC_XFER_ALIGN;
    case 9: return _PC_SYMLINK_MAX;
    case 10: return _PC_SYNC_IO;
    case 11: return _PC_NAME_MAX;
    default: return -1;
    }
}

/* Distinguish an unlimited result from failure using the same initial errno for both calls. */
static inline void fixture_prepare(void) { errno = 0; }

/* Check the exact native long and errno without converting through a fixed-width Wove integer. */
static inline bool fixture_path_result(int32_t selector, long actual, int32_t saved_errno) {
    errno = 0;
    long expected = path_reference(".", selector);
    int error = errno;
    return actual == expected && saved_errno == error;
}

/* Compare descriptor queries independently, including invalid descriptor and selector failures. */
static inline bool fixture_descriptor_result(int32_t fd, int32_t selector, long actual, int32_t saved_errno) {
    errno = 0;
    long expected = descriptor_reference(fd, selector);
    int error = errno;
    return actual == expected && saved_errno == error;
}

/* Own one real directory descriptor, closing partial setup before reporting failure. */
static inline int32_t fixture_open(void) {
    int fd = open(".", O_RDONLY);
    struct stat status;
    /* No descriptor escapes a failed setup. */
    if (fd < 0) { return -1; }
    /* The success path proves the fixture is querying a directory. */
    if (fstat(fd, &status) != 0 || !S_ISDIR(status.st_mode)) {
        close(fd);
        return -1;
    }
    return fd;
}

/* Prove the Wove close released the exact descriptor opened for this case. */
static inline bool fixture_closed(int32_t fd, int32_t status) {
    errno = 0;
    int result = fcntl(fd, F_GETFD);
    return status == 0 && result == -1 && errno == EBADF;
}
#endif
