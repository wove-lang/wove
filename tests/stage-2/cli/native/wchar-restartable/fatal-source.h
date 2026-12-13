// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_RESTARTABLE_FATAL_SOURCE_H
#define WOVE_RESTARTABLE_FATAL_SOURCE_H
#include <wchar.h>
struct fixture_fatal_source { char bytes[2]; wchar_t wide[2]; };
// Return fixture-owned terminated native arrays by value, without any heap allocation.
static inline struct fixture_fatal_source fixture_fatal_source(void) {
 struct fixture_fatal_source result = {{'A', 0}, {L'A', 0}};
 return result;
}
// Borrow the actual byte array inside the caller's original native record.
static inline const char *fixture_fatal_bytes(const struct fixture_fatal_source *source) {
 return source->bytes;
}
// Borrow the actual wide array inside the caller's original native record.
static inline const wchar_t *fixture_fatal_wide(const struct fixture_fatal_source *source) {
 return source->wide;
}
#endif
