// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_CSTR_VIEW_FIXTURE_H
#define WOVE_CSTR_VIEW_FIXTURE_H
#include <errno.h>
#include <stdint.h>
#include <string.h>

// Compare an admitted original pointer with the independently borrowed backing and expected prefix.
static inline int32_t fixture_original(const char *input, const uint8_t *backing,
        uint32_t extent, uint32_t offset, uint32_t length) {
    if (offset >= extent || input != (const char *)(backing + offset)) { return 1; }
    if (errno != 73 || strlen(input) != length) { return 2; }
    return 42;
}
// Check the same identity contract for an authored native char alias.
static inline int32_t fixture_character(const char *input, const char *backing, uint32_t extent) {
    if (input == NULL) { return errno == 73 ? 42 : 8; }
    if (extent != 3 || input != backing || input[0] != 'A' || input[1] != 0 || input[2] != 'Z') { return 3; }
    if (errno != 73) { return 4; }
    return 42;
}
// Observe explicit absence without reading memory or changing errno.
static inline int32_t fixture_absent(const char *input) { return input == NULL && errno == 73 ? 42 : 5; }
// A copied adapter must still use detached storage while preserving the original bytes.
static inline int32_t fixture_copy(const char *input, const uint8_t *backing, uint32_t extent) {
    if (input == (const char *)backing || extent != 2 || input[0] != 'B' || input[1] != 'C' || input[2] != 0) { return 6; }
    return 42;
}
// Raw copying preserves bytes after an embedded NUL and adds its own final terminator.
static inline int32_t fixture_raw_copy(const char *input, const uint8_t *backing, uint32_t extent) {
    if (input == (const char *)backing || extent != 3 || memcmp(input, backing, extent) != 0 || input[extent] != 0) { return 7; }
    return 42;
}
// Fatal-admission cases must stop before executing the callee.
static inline int32_t fixture_forbidden(const char *input) { (void)input; return 99; }
// The nullable declaration still requires termination whenever input is present.
static inline int32_t fixture_forbidden_nullable(const char *input) { return fixture_forbidden(input); }
// Shared and exclusive views must be checked before either native access begins.
static inline int32_t fixture_overlap(const char *input, uint8_t *output, uint32_t extent) {
    (void)input; (void)output; (void)extent; return 42;
}
#endif
