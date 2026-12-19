/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <sys/un.h>
#include <stdio.h>

/* Record each entry and return a count that would fit only after truncation, or zero. */
static inline size_t measure(const struct sockaddr_un *address) {
    fputc('M', stderr);
    return address->sun_path[0] == 'x' ? 4294967299ULL : 0;
}
