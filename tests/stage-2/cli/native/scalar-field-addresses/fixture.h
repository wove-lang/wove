/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_SCALAR_FIELD_FIXTURE_H
#define WOVE_SCALAR_FIELD_FIXTURE_H
#include <stddef.h>
#include <wchar.h>
/* Write the two original distinct scalar slots after checking their initial values. */
static inline int fixture_siblings(wchar_t *left, wchar_t *right, const char *input) {
    if (left == right || *left != (wchar_t)85 || *right != (wchar_t)85 || (unsigned char)input[0] != 65) return 1;
    *left = (wchar_t)77;
    *right = (wchar_t)(unsigned char)input[0];
    return 42;
}
#endif
