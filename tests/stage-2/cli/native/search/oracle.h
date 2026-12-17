// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_SEARCH_ORACLE_H
#define WOVE_SEARCH_ORACLE_H
#include <search.h>
#include <stdint.h>
#include <stdlib.h>

static int tree_events;
// Record traversal and key cleanup in the order received.
static inline void tree_event(int event) { tree_events = tree_events * 10 + event; }
// Observe native callback delivery without exposing node storage.
static inline int tree_trace(void) { return tree_events; }
// Keep the target-native element width visible as the original caller argument.
static inline size_t fixture_width(void) { return sizeof(int32_t); }
// Make zero-count callbacks and callbacks after failed bounds or width checks fail visibly.
static inline int32_t fixture_forbidden(void) { abort(); }

#include <stdbool.h>
#include <stdio.h>
static uintptr_t search_key_address;
static uintptr_t search_base_address;
static size_t search_prefix;
static unsigned search_comparisons;
static unsigned search_width_calls;
// Record only original address bits and the pre-call initialized prefix for callback observations.
static inline void prepare_search(const int32_t *key, const int32_t *base, const size_t *count) {
 search_key_address = (uintptr_t)key;
 search_base_address = (uintptr_t)base;
 search_prefix = *count;
 search_comparisons = 0;
}
// Check both callback operands against their original invocation sources before reading values.
static inline int32_t observe_search(const int32_t *key, const int32_t *element) {
 bool original = false;
 // Only the original logical prefix supplies callback elements.
 for (size_t i = 0; i < search_prefix; ++i) {
  if ((uintptr_t)element == search_base_address + i * sizeof *element) { original = true; }
 }
 if ((uintptr_t)key != search_key_address || !original) { abort(); }
 ++search_comparisons;
 return *key == *element ? 0 : 1;
}
// Keep the caller's target-native width and its once-only evaluation observable.
static inline size_t search_width(bool invalid) {
 ++search_width_calls;
 return invalid ? 0 : sizeof(int32_t);
}
// Observe opaque result identity without exposing a Wove pointee or storing the result.
static inline bool search_result(void *result, uint32_t index) {
 return (uintptr_t)result == search_base_address + index * sizeof(int32_t)
  && (search_prefix == 0 ? search_comparisons == 0 : search_comparisons != 0);
}
// Every authored default-path native call evaluates its width exactly once.
static inline bool search_finished(void) { return search_width_calls == 3; }
// Preserve all native count bits for the pre-entry overflow control.
static inline size_t search_max(void) { return SIZE_MAX; }
#endif
