// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <aio.h>
#include <signal.h>
#include <stdlib.h>

// Inspect the completed native buffer only after result collection.
static inline int check_bytes(const struct aiocb *request) {
 const volatile unsigned char *data = request->aio_buf;
 return request->aio_nbytes == 2 && data[0] == 'A' && data[1] == 'B';
}
