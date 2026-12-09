// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_NULLABLE_CALL_ORIGIN_H
#define WOVE_NULLABLE_CALL_ORIGIN_H
#include <stddef.h>
#include <stdint.h>
// Observe exact caller pointers, values and invocation order through a supplied native output.
static inline int32_t fixture_read(const uint8_t *first, const uint8_t *second, uint32_t count, uint32_t *trace) {
    if (count != 1 || second == NULL) { return -1; }
    if (first != NULL && first != second) { return -2; }
    *trace = *trace * 10 + (first == NULL ? 1 : 2);
    return first == NULL ? second[0] : first[0];
}
// An exclusive second argument cannot alias a live shared first argument under the Wove contract.
static inline int32_t fixture_write(const uint8_t *first, uint8_t *second, uint32_t count) {
    if (count != 1 || first == NULL || second == NULL) { return -1; }
    second[0] = first[0];
    return 42;
}
#endif
