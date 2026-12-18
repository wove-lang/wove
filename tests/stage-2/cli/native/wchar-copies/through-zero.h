// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TYPED_ZERO_FIXTURE_H
#define WOVE_TYPED_ZERO_FIXTURE_H
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
static const wchar_t *zero_destination;
static const wchar_t *zero_source;
static unsigned zero_effect;
// Record independently borrowed original subview addresses before the exclusive native call.
static inline void zero_prepare(const wchar_t *destination, size_t destination_count,
 const wchar_t *source, size_t source_count) {
 (void)destination_count; (void)source_count;
 zero_destination = destination; zero_source = source; zero_effect = 0; errno = 73;
}
// Every actual effect must run once in the original order, including before a rejected extent.
static inline uint32_t zero_index(uint32_t ordinal) {
 static const char labels[] = "DSE";
 if (ordinal != zero_effect || ordinal > 2) { return 0; }
 ++zero_effect; (void)putchar(labels[ordinal]); return 1;
}
// Native entry is observable and receives the original addresses and operands after typed admission.
static inline wchar_t *zero_copy(wchar_t *destination, const wchar_t *source, uint32_t marker) {
 (void)putchar('N');
 // A failed original-address, argument-effect or errno witness must fail the native result check.
 if (destination != zero_destination || source != zero_source || marker != 1 || zero_effect != 3 || errno != 73) {
  return NULL;
 }
 return wcscpy(destination, source);
}
// Preserve the destination-start result and errno without lending the temporary source to the result.
static inline int32_t zero_observe(wchar_t *result) {
 return result == zero_destination && errno == 73 ? 42 : 1;
}
// Source-before-destination order and two relations reuse the same original typed source requirement.
static inline int32_t zero_pair(const wchar_t *source, wchar_t *first, wchar_t *second) {
 if (first == second || source[0] != (wchar_t)65536 || source[1] != 0) { return 1; }
 (void)wcscpy(first, source); (void)wcscpy(second, source);
 return first[0] == source[0] && first[1] == 0 && second[0] == source[0] && second[1] == 0 ? 42 : 2;
}
// Retain the original terminator as a present empty token before reporting exhaustion.
static inline wchar_t *zero_token(wchar_t *input, wchar_t **slot) {
 wchar_t *result = input ? input : *slot;
 *slot = input ? input + wcslen(input) : NULL;
 return result;
}
static int32_t zero_releases;
// Supply an empty owner or native absence independently of allocator failure.
static inline wchar_t *zero_dup(const wchar_t *source) {
 return *source == 0 ? calloc(1, sizeof(wchar_t)) : NULL;
}
// Count even an erroneous release of a null result.
static inline void zero_drop(wchar_t *value) {
 ++zero_releases;
 free(value);
}
// Observe the count after the caller has left the copy scope.
static inline int32_t zero_drops(void) { return zero_releases; }
#endif
