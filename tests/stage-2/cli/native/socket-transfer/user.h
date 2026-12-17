// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <sys/types.h>
#include <sys/socket.h>

// Report truncation beyond the original storage without writing past the offered byte.
static inline int report_length(struct msghdr *row) {
    if (!row->msg_name || row->msg_namelen != 1) return -1;
    *(unsigned char *)row->msg_name = 42;
    row->msg_namelen = sizeof(struct sockaddr_storage) + 1;
    return 0;
}
