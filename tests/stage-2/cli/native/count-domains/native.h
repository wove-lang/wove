/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_COUNT_DOMAINS_H
#define WOVE_COUNT_DOMAINS_H
#include <stdint.h>
#include <stddef.h>
#define FIXTURE_MIN 0
#define FLOATING 3.0
#define RUNTIME fixture_runtime_limit()
#define FIXTURE_MAX 3
__extension__ typedef unsigned _BitInt(128) fixture_wide;
int32_t fixture_pair(const unsigned char *, const unsigned char *, int32_t);
int32_t fixture_unsigned(const unsigned char *, uint64_t);
int32_t fixture_wide_count(const unsigned char *, fixture_wide);
fixture_wide fixture_huge(void);
int32_t fixture_count(void);
uint32_t fixture_calls(void);
int32_t fixture_forbidden(const unsigned char *, int32_t);
int32_t fixture_original_zero(const unsigned char *, int32_t);
int32_t fixture_nullable(const unsigned char *, int32_t);
int32_t fixture_scalar(int32_t);
int32_t fixture_reference(unsigned char *, int32_t *);
int32_t fixture_runtime_limit(void);
#endif
