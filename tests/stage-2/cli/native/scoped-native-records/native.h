// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_RECORD_RESULT_REDUCTION_H
#define WOVE_RECORD_RESULT_REDUCTION_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
struct TestRecord { int64_t value; uint32_t marker; };
int64_t record_seed_number(void);
int64_t record_seed_bad(void);
void record_reset_count(void);
uint32_t record_count(void);
struct TestRecord record_seed_output(void);
struct TestRecord *record_convert(const int64_t *number, struct TestRecord *output);
bool record_observe(struct TestRecord *result);
int32_t record_pair(struct TestRecord *output, struct TestRecord snapshot);
int32_t record_pair_field(struct TestRecord *output, uint32_t marker);
const struct TestRecord *record_const(const struct TestRecord *output);
struct TestRecord *record_value(struct TestRecord output);
struct TestRecord *record_optional(const int64_t *number, struct TestRecord *output);
void record_publish(struct TestRecord *source, struct TestRecord **result);
#endif
