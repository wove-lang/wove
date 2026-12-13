// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_NATIVE_INOUT_FIXTURE_H
#define WOVE_NATIVE_INOUT_FIXTURE_H
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef const uint8_t *inout_cursor;
inout_cursor inout_first(const uint8_t *input, uint32_t count);
inout_cursor inout_other(const uint8_t *input, uint32_t count);
inout_cursor inout_raw(const uint8_t *input, uint32_t count);
int32_t inout_step(inout_cursor *cursor);
int32_t inout_always(inout_cursor *cursor);
int32_t inout_after(inout_cursor *cursor, int32_t later);
int32_t inout_pair(inout_cursor *left, inout_cursor *right);
int32_t inout_publish(const uint8_t *input, uint32_t count, inout_cursor *out);
bool inout_at(inout_cursor cursor, const uint8_t *input, uint32_t count, uint32_t index);
int32_t inout_read(inout_cursor cursor);
bool inout_counts(uint32_t calls, uint32_t writes);
void inout_reset(void);
bool inout_native_control(void);
#endif
