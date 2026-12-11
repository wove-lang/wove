// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_MUTABLE_CSTR_VIEW_H
#define WOVE_MUTABLE_CSTR_VIEW_H
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
static const unsigned char *original;
static uint32_t observed_capacity;
// Remember an independently supplied original address without retaining access authority in Wove.
static inline void view_prepare(const unsigned char *buffer, uint32_t length, uint32_t start) {
 (void)length; original = buffer + start;
}
// Write only the declared prefix and preserve the original pointer and raw capacity.
static inline char *view_touch(char *text, uint32_t capacity) {
 observed_capacity = capacity;
 // A zero count observes the original pointer without modifying any byte.
 if (capacity > 0) { text[0] = 'B'; }
 return text;
}
// Preserve an original mutable count pointer and its initial product bound.
static inline char *view_product(char *text, uint32_t width, uint32_t *count) {
 uint32_t capacity = width * *count; ++*count; return view_touch(text, capacity);
}
// The second symbol exercises the opposite and repeated annotation order.
static inline char *view_reverse(char *text, uint32_t capacity) { return view_touch(text, capacity); }
// An unbounded mutable terminated view uses the same original char-pointer ABI.
static inline char *view_plain(char *text) { text[0] = 'D'; return text; }
// Preserve the same mutable native-char identity for an authored alias.
static inline char *view_character(char *text) { return view_plain(text); }
// Readonly composed contracts retain a const original pointer and full-view termination.
static inline uint32_t view_read(const char *text, uint32_t capacity) { (void)capacity; return (uint32_t)strlen(text); }
// Compare only the returned opaque pointer and the unmodified native count operand.
static inline bool view_same(char *result, uint32_t capacity) { return (const void *)result == original && observed_capacity == capacity; }
// Deliberately consume the input terminator; the pragma promises no post-call termination.
static inline void view_destroy(char *text) { text[strlen(text)] = 'Z'; }
// A nullable mutable formal has an exact char-pointer null ABI and no borrowed storage when absent.
static inline bool view_absent(char *text) { return text == NULL; }
// A checked overlapping call must be refused before either native access.
static inline void view_overlap(char *text, const char *source, uint32_t capacity) {
 (void)text; (void)source; (void)capacity;
}
#endif
