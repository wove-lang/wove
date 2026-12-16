// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <errno.h>
#include <fcntl.h>
#include <ndbm.h>
#include <string.h>

// Distinguish missing records from present binary values with embedded zero.
static inline int verify_datum(datum item, int expected) {
 if (expected < 0) return item.dptr == NULL;
 const unsigned char bytes[] = {'a', 0, (unsigned char)expected};
 return item.dptr && item.dsize == sizeof bytes && !memcmp(item.dptr, bytes, sizeof bytes);
}

// Observe the original descriptor immediately after explicit or automatic release.
static inline int released(int fd) {
 return fd >= 0 && fcntl(fd, F_GETFD) == -1 && errno == EBADF;
}
