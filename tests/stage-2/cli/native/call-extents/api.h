// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "counts.h"
static int fixture_calls;
// Sum only the selected native number of elements from the original caller storage.
static inline int extent_read(const int *data) {
    int total = 0;
    for (unsigned i = 0; i < FIXTURE_COUNT; ++i) { total += data[i]; }
    ++fixture_calls;
    return total;
}
// Write the native prefix and leave any larger caller suffix alone.
static inline void extent_write(int *data) {
    for (unsigned i = 0; i < FIXTURE_COUNT; ++i) { data[i] = (int)i + 1; }
    ++fixture_calls;
}
// Forward the declared count unchanged, independently of the same-named header constant.
static inline unsigned extent_formal(const int *data, unsigned native_count) {
    ++fixture_calls;
    return native_count ? (unsigned)data[native_count - 1] : 42u;
}
// A zero bound permits an empty loan without dereferencing its pointer.
static inline int extent_zero(const int *data) { (void)data; ++fixture_calls; return 42; }
// A trap must prevent this callee from executing.
static inline int extent_never(const int *data) { (void)data; return 99; }
// Report the actual number of entered native calls.
static inline int extent_calls(void) { return fixture_calls; }
