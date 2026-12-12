/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_TEST_INIT_BIT_H
#define WOVE_TEST_INIT_BIT_H
#include <stdint.h>
__extension__ typedef unsigned __int128 bit_flags;
__extension__ typedef unsigned __int128 bit_count;
__extension__ typedef __int128 bit_offset;
#define BIT_IGNORE ((bit_flags)1 << 100)
#define BIT_OTHER ((bit_flags)1 << 99)
enum { BIT_BOUND = 0x40000000, BIT_EXTRA = 2 };
struct bit_owner { bit_flags flags; unsigned identity; };
struct bit_record { bit_offset low; bit_offset high; };
int32_t bit_case(const char *text);
bit_flags bit_make_flags(int32_t set);
bit_flags bit_capture_flags(bit_flags flags);
bit_count bit_size(int32_t mode);
struct bit_record bit_value(int32_t position);
void bit_setup(int32_t mode, const char *source, uint32_t length, struct bit_record *records);
uint64_t bit_exec_flags(void);
int32_t bit_flip(bit_flags *flags);
int32_t bit_init(struct bit_owner *owner, bit_flags flags, int32_t status);
int32_t bit_plain_init(struct bit_owner *owner, bit_flags flags, int32_t status);
void bit_mutate(struct bit_owner *owner);
int32_t bit_run(const struct bit_owner *owner, const char *source, bit_count count, struct bit_record *records, uint64_t flags);
int32_t bit_zero(const struct bit_owner *owner, const char *source, bit_count count, struct bit_record *records, uint64_t flags);
void bit_drop(struct bit_owner *owner);
#endif
