/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_UIO_LARGE_ORACLE_H
#define WOVE_UIO_LARGE_ORACLE_H
#include <stdbool.h>
#include <stdio.h>
#include <sys/types.h>
#if defined(WOVE_UIO_64)
typedef off64_t UioOffset;
#else
typedef off_t UioOffset;
#endif
bool uio_initialize(FILE *actual,FILE *reference);
void uio_remember(FILE *actual,FILE *reference);
bool uio_dropped(void);
UioOffset uio_zero(void);
UioOffset uio_one(void);
UioOffset uio_three(void);
UioOffset uio_four(void);
UioOffset uio_wide(void);
UioOffset uio_current(void);
UioOffset uio_negative(void);
void uio_clear(unsigned char *first,unsigned char *second);
void uio_read_reference(FILE *reference,int fd,int count,UioOffset offset,int flags);
bool uio_read_matches(FILE *actual,FILE *reference,const unsigned char *first,const unsigned char *second,ssize_t result,int error);
void uio_write_reference(FILE *reference,int fd,int count,UioOffset offset,int flags);
bool uio_write_matches(FILE *actual,FILE *reference,ssize_t result,int error);
bool uio_count_is(ssize_t result,int expected);
bool uio_rewind(FILE *actual,FILE *reference);
bool uio_cursor_is(FILE *actual,UioOffset expected);
#endif
