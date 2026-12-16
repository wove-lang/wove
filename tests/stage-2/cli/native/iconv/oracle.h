// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <iconv.h>

// Check both byte advances and the remaining native counts after each call.
static inline int verify_step(size_t result, char *src, char *in, size_t left,
                              char *dst, char *out, size_t room, int done) {
    return result == (done ? 0 : (size_t)-1) && in == src + 1 + done &&
           left == 1u - done && out == dst + 1 + done && room == 0 &&
           dst[0] == 'A' && (!done || dst[1] == 'B');
}
