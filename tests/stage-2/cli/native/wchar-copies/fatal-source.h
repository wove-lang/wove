// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_WIDE_COPY_FATAL_SOURCE_H
#define WOVE_WIDE_COPY_FATAL_SOURCE_H
#include <wchar.h>
struct fixture_copy_source { wchar_t values[3]; };
// Return real initialized native backing by value so fatal exit needs no heap-source cleanup.
static inline struct fixture_copy_source fixture_copy_source(void) {
 struct fixture_copy_source source = {{L'A', L'B', 0}};
 return source;
}
// Borrow the original native array inside this caller's live source record.
static inline const wchar_t *fixture_copy_input(const struct fixture_copy_source *source) {
 return source->values;
}
#endif
