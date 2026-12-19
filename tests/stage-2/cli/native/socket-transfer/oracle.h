/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_SOCKET_TRANSFER_ORACLE_H
#define WOVE_SOCKET_TRANSFER_ORACLE_H
#include <stddef.h>
#include <sys/types.h>
#include <sys/socket.h>
#define TRANSFER_CAPACITY sizeof(struct sockaddr_storage)
int transfer_partial(void);
int transfer_listener(void);
int transfer_setup(void);
int transfer_descriptor(int side);
int transfer_nonblock(int enable);
int transfer_flags(int peek, int waitall);
ssize_t transfer_native_send(size_t count, int flags, int invalid);
ssize_t transfer_native_recv(size_t count, int flags, int invalid);
int transfer_expected_errno(void);
int transfer_output_matches(const void *output, size_t count);
int transfer_native_shutdown(void);
int transfer_cleanup(void);
#endif
