/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_UNISTD_LARGE_ORACLE_H
#define WOVE_UNISTD_LARGE_ORACLE_H
#include <stdbool.h>
#include <sys/types.h>
#if defined(WOVE_UNISTD_64)
typedef off64_t LargeOffset;
#else
typedef off_t LargeOffset;
#endif
bool large_setup(void);
bool large_cleanup(void);
int large_actual(void);
void large_clear(unsigned char *data);
void large_seed(unsigned char *data);
size_t large_count(unsigned value);
LargeOffset large_zero(void);
LargeOffset large_one(void);
LargeOffset large_two(void);
LargeOffset large_three(void);
LargeOffset large_wide(void);
LargeOffset large_negative(void);
bool large_count_is(ssize_t value,int expected);
void large_prepare_read(int fd,size_t count,LargeOffset offset);
bool large_read_matches(const unsigned char *data,ssize_t result,int observed_errno);
void large_prepare_write(int fd,const unsigned char *data,size_t count,LargeOffset offset);
bool large_write_matches(ssize_t result,int observed_errno);
void large_prepare_seek(int fd,LargeOffset offset,int origin);
bool large_seek_matches(LargeOffset result,int observed_errno);
bool large_files_small(void);
void large_prepare_ftruncate(int fd,LargeOffset length);
void large_prepare_truncate(LargeOffset length);
void large_prepare_missing(LargeOffset length);
bool large_status_matches(int result,int observed_errno);
#endif
