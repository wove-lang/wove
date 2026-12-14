/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "oracle.h"
#include <errno.h>

static wchar_t expected_input[4];
static wchar_t expected_output[8];
static const wchar_t *original_input;
static size_t original_width;
static size_t capacity;
static size_t expected_result;
static int expected_errno;

/* Reuse the canonical owned locale fixture pattern without changing the public acquisition API. */
locale_t transform_locale(void) {
    return newlocale(LC_COLLATE_MASK, "C", (locale_t)0);
}

/* Bound only fixture enumeration, preserving the full native result for independent comparison. */
unsigned int transform_limit(size_t required) {
    return required <= 5 ? (unsigned int)required + 2 : 0;
}

/* Record a genuine native transformation with the same explicit locale and pointer/query mode. */
bool transform_prepare(const wchar_t *input, size_t width, size_t count,
                       locale_t locale, bool null_output) {
    /* These are only fixture-owned snapshot capacities, not restrictions on the declared native API. */
    if (!input || width > 3 || count > 6 || !locale || (null_output && count)) {
        return false;
    }
    original_input = input;
    original_width = width;
    capacity = count;
    wmemcpy(expected_input, input, width);
    expected_input[width] = L'\0';
    wmemset(expected_output, L'Z', 8);
    errno = EDOM;
    expected_result = wcsxfrm_l(null_output ? NULL : expected_output + 1,
                               expected_input, count, locale);
    expected_errno = errno;
    errno = EDOM;
    return expected_errno == EDOM;
}

/* Read transformed output only on success with a complete key; always retain outside-capacity canaries. */
bool transform_observe(const wchar_t *output, size_t width,
                       const wchar_t *input, size_t input_width,
                       size_t result, int error) {
    /* Null query observations inspect no destination storage. */
    if (input != original_input || input_width != original_width
        || wmemcmp(input, expected_input, input_width) || result != expected_result
        || error != expected_errno || (width != 0 && width != 8)) {
        return false;
    }
    /* A query has no output, and a present zero-capacity view leaves all its storage unchanged. */
    if (width == 0) {
        return capacity == 0;
    }
    /* Native writes cannot escape the caller's offset count-sized destination prefix. */
    if (!output || output[0] != L'Z') {
        return false;
    }
    /* Check every element outside the count-sized native destination, even after truncation. */
    for (size_t index = capacity + 1; index < width; ++index) {
        /* These suffix elements remain defined independently of the transformed prefix. */
        if (output[index] != L'Z') {
            return false;
        }
    }
    /* A short or exact-length capacity leaves its entire permitted output unspecified. */
    if (result >= capacity) {
        return true;
    }
    return wmemcmp(output + 1, expected_output + 1, result + 1) == 0;
}
