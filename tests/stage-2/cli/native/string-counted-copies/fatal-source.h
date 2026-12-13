// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_COUNTED_STRING_COPY_FATAL_SOURCE_H
#define WOVE_COUNTED_STRING_COPY_FATAL_SOURCE_H
struct fixture_counted_copy_source { char values[3]; };
// Return the original initialized source bytes by value so fatal exit needs no heap-source cleanup.
static inline struct fixture_counted_copy_source fixture_counted_copy_source(void) {
 struct fixture_counted_copy_source source = {{65, 66, 67}};
 return source;
}
// Borrow the original native array inside this caller's live source record.
static inline const char *fixture_counted_copy_input(const struct fixture_counted_copy_source *source) {
 return source->values;
}
#endif
