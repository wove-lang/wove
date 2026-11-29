/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#ifndef WOVE_TEST_BOUNDED_VOID_POINTER_MISMATCH_H
#define WOVE_TEST_BOUNDED_VOID_POINTER_MISMATCH_H

#include <stddef.h>

extern void mutable_bytes(unsigned char *output, size_t count);
extern void shared_bytes(const unsigned char *input, size_t count);
extern void mutable_const(const void *output, size_t count);
extern void shared_unqualified(void *input, size_t count);

#endif
