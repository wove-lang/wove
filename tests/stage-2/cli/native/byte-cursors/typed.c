/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "typed.h"
#include "wove_runtime.h"
#include <stdio.h>
static uint32_t order;
/* Observe original element stride and alignment without dereferencing a one-past boundary. */
bool typed_word_original(const typed_word *cursor, const typed_word *source, uint32_t count, uint32_t index) {
 return index <= count && cursor == (index == 0 ? source : source + index) && (uintptr_t)cursor % _Alignof(typed_word) == 0;
}
/* Observe the canonical native wide character backing with no factory or conversion wrapper. */
bool typed_wide_original(const wchar_t *cursor, const wchar_t *source, uint32_t count, uint32_t index) {
 return index <= count && cursor == (index == 0 ? source : source + index) && (uintptr_t)cursor % _Alignof(wchar_t) == 0;
}
/* Exercise a native scalar alias whose floating category is observed after registration. */
bool typed_real_original(const typed_real *cursor, const typed_real *source, uint32_t count, uint32_t index) {
 return index <= count && cursor == (index == 0 ? source : source + index) && (uintptr_t)cursor % _Alignof(typed_real) == 0;
}
/* Supply an initialized native floating value without assuming a Wove scalar spelling. */
typed_real typed_real_value(void) { return 1.25; }
/* Record once-only index evaluation and select an initialized interior element. */
uint32_t typed_index(void) { ++order; return 1; }
/* Observe shared fixture state independently of generated module grouping. */
uint32_t typed_order(void) { return order; }
/* Read only the original initialized interior element selected by the caller. */
typed_word typed_word_value(const typed_word *cursor) { return *cursor; }
/* Invalid construction must trap before this observable native consumer. */
int32_t typed_forbidden(const typed_word *cursor) { (void)cursor; puts("entered forbidden typed cursor consumer"); return 99; }

/* Exercise the runtime stride guard through a fixture-owned malformed native descriptor. */
int32_t typed_bad_stride(void) {
 _Alignas(typed_word) unsigned char storage[2 * sizeof(typed_word)] = {0};
 wvrt_slice source = {storage, 2, 1};
 (void)wvrt_native_array_cursor(source, 1, sizeof(typed_word), _Alignof(typed_word), 77, 11, 22);
 return typed_forbidden(NULL);
}
/* Reject an unaligned actual address before forming a typed boundary. */
int32_t typed_bad_alignment(void) {
 _Alignas(typed_word) unsigned char storage[2 * sizeof(typed_word) + 1] = {0};
 wvrt_slice source = {storage + 1, 1, sizeof(typed_word)};
 (void)wvrt_native_array_cursor(source, 0, sizeof(typed_word), _Alignof(typed_word), 77, 11, 22);
 return typed_forbidden(NULL);
}
/* Reject a complete extent whose multiplication cannot fit size_t. */
int32_t typed_bad_extent(void) {
 _Alignas(typed_word) unsigned char storage[sizeof(typed_word)] = {0};
 wvrt_slice source = {storage, UINT32_MAX, SIZE_MAX};
 (void)wvrt_native_array_cursor(source, 1, SIZE_MAX, _Alignof(typed_word), 77, 11, 22);
 return typed_forbidden(NULL);
}
/* Reject native address overflow before doing arithmetic or dereferencing fixture-only pointer bits. */
int32_t typed_bad_address(void) {
 uintptr_t address = UINTPTR_MAX - UINTPTR_MAX % _Alignof(typed_word);
 wvrt_slice source = {(const void *)address, 2, sizeof(typed_word)};
 (void)wvrt_native_array_cursor(source, 1, sizeof(typed_word), _Alignof(typed_word), 77, 11, 22);
 return typed_forbidden(NULL);
}
