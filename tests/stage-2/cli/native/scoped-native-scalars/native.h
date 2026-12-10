// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TEST_SCALAR_ADDRESS_H
#define WOVE_TEST_SCALAR_ADDRESS_H
#include <stdbool.h>
#include <stdint.h>
#include <time.h>
struct ScalarRecord { uintptr_t value; };
uintptr_t seed_word(void);
double seed_real(void);
struct ScalarRecord seed_record(void);
void *alias_word(const uintptr_t *word, unsigned char *output, uint32_t count);
void *alias_time(const time_t *word, unsigned char *output, uint32_t count);
void *alias_i32(const int32_t *word, unsigned char *output, uint32_t count);
void *alias_real(const double *word, unsigned char *output, uint32_t count);
void *alias_record(const struct ScalarRecord *word, unsigned char *output, uint32_t count);
void *alias_value(uintptr_t word, unsigned char *output, uint32_t count);
void *alias_reversed(unsigned char *output, uint32_t count, const uintptr_t *word);
void write_word(const uintptr_t *word, unsigned char *output, uint32_t count);
uint32_t touch_word(uintptr_t *word);
bool cursor_matches(void *cursor, uint32_t count);
uint32_t next_start(void);
uint32_t next_end(void);
uint32_t next_count(void);
bool evaluated_once(void);
#endif
