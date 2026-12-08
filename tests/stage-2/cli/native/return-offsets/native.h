// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TEST_RETURN_OFFSETS_H
#define WOVE_TEST_RETURN_OFFSETS_H
#include <stdbool.h>
#include <stdint.h>
const void *fixture_bytes(const char *, int32_t, const char *, const char *, int32_t, char **);
const void *fixture_raw(const char *, const char *);
const void *fixture_units(const uint16_t *, int32_t, const uint64_t *, int32_t, uint16_t **, uint64_t **);
const void *fixture_words(const uint16_t *, int32_t, const uint64_t *, int32_t, uint16_t **, uint64_t **);
const void *fixture_generic_bytes(const char *);
bool fixture_errno_ok(void);
int32_t fixture_calls(void);
void fixture_arm(bool);
const void *fixture_mixed(const char *, const uint16_t *, int32_t, uint16_t **);
#endif
