// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <errno.h>

#if defined(WOVE_PATTERN_WIDTH)
static unsigned char expected[64];
static const unsigned char *original_destination;
static size_t original_length;
static int expected_errno;

// Keep the native pattern width as an independent fixture input.
static inline uint32_t pattern_width(void) { return WOVE_PATTERN_WIDTH; }

// Cover zero, short, exact and truncated repeated patterns at original native width.
static inline size_t pattern_count(int32_t index) {
 const size_t counts[] = {0, 1, WOVE_PATTERN_WIDTH - 1, WOVE_PATTERN_WIDTH,
                         WOVE_PATTERN_WIDTH + 1, 2 * WOVE_PATTERN_WIDTH + 3};
 return counts[index];
}

// Capture original canaries and run the actual native reference with an independently selected count.
static inline bool pattern_prepare(const unsigned char *destination, size_t length,
                                   const unsigned char *pattern, size_t width, int32_t index) {
 if (length != 2 * WOVE_PATTERN_WIDTH + 5 || width != WOVE_PATTERN_WIDTH + 2 || length > sizeof(expected)) return false;
 original_destination = destination;
 original_length = length;
 memcpy(expected, destination, length);
 errno = EDOM;
// Select the actual native reference declared in this fixture profile.
#if WOVE_PATTERN_WIDTH == 4
 memset_pattern4(expected + 1, pattern + 1, pattern_count(index));
#elif WOVE_PATTERN_WIDTH == 8
 memset_pattern8(expected + 1, pattern + 1, pattern_count(index));
#elif WOVE_PATTERN_WIDTH == 16
 memset_pattern16(expected + 1, pattern + 1, pattern_count(index));
#endif
 expected_errno = errno;
 errno = EDOM;
 return true;
}

// Observe the exact destination bytes, neighboring canaries and native errno after source reuse.
static inline bool pattern_observe(void) {
 const int observed_errno = errno;
 return observed_errno == expected_errno && memcmp(original_destination, expected, original_length) == 0;
}
#endif
