/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_GATHER_FIXTURE_H
#define WOVE_GATHER_FIXTURE_H
#include <stddef.h>
#include <stdint.h>
#define FIXTURE_MAX 2
struct fixture_span { const unsigned char *data; size_t length; };
/* Preserve native descriptor stride and pointer identity while reading shared duplicate backing. */
static inline int32_t fixture_gather(const struct fixture_span *vectors, int32_t count, const unsigned char *expected, size_t expected_size) {
 /* The authored count domain grants no access for the original invalid count. */
 if (count < 0 || count > FIXTURE_MAX) { return count == -1 ? -17 : -19; }
 /* Zero count has its actual ordinary native result and no element access. */
 if (count == 0) { return 7; }
 return count == 2 && expected_size == 3 && vectors[0].data == expected && vectors[1].data == expected + 1 && vectors[0].length == 3 && vectors[1].length == 2 && vectors[0].data[0] == 97 && vectors[1].data[0] == 98 ? 42 : 1;
}
struct fixture_envelope { struct fixture_span inner; };
/* Read complete nested descriptor components using their original declared C layout. */
static inline int32_t fixture_nested(const struct fixture_envelope *vectors, int32_t count) {
 return count == 2 && vectors[0].inner.data[0] == 97 && vectors[1].inner.data[0] == 98 ? 42 : 1;
}
/* An unconditional gather needs its original ordinary count obligation at every call. */
static inline int32_t fixture_plain(const struct fixture_span *vectors, int32_t count) {
 return count == 2 && vectors[0].data[0] == 97 && vectors[1].data[0] == 98 ? 42 : 1;
}
/* This entry must never run when its original descriptor or absence obligation fails. */
static inline int32_t fixture_forbidden(const struct fixture_span *vectors, int32_t count) {
 (void)vectors; (void)count; return 99;
}
#endif
