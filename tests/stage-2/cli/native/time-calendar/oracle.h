// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_CALENDAR_ORACLE_H
#define WOVE_CALENDAR_ORACLE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
bool calendar_setup(void);
struct tm calendar_seed(uint32_t index);
int32_t calendar_field(const struct tm *calendar, uint32_t index);
void calendar_prepare_mktime(const struct tm *calendar);
bool calendar_observe_mktime(const struct tm *calendar, time_t result);
bool calendar_prepare_format(const struct tm *calendar, const char *format,
 const char *output, size_t length, size_t start, size_t capacity);
bool calendar_observe_format(size_t result);
size_t calendar_max_capacity(void);
void calendar_prepare_parse(const struct tm *calendar, const char *text, const char *format);
bool calendar_observe_parse(const struct tm *calendar, char *result);
bool calendar_parse_pointer(char *result);
bool calendar_prepare_ascii(const struct tm *calendar, const char *output,
 size_t length, size_t start);
bool calendar_observe_ascii(char *result);
bool calendar_ascii_pointer(char *result);
time_t calendar_seed_time(uint32_t index);
bool calendar_prepare_ctime(const time_t *timer, const char *output,
 size_t length, size_t start);
bool calendar_observe_ctime(char *result);
bool calendar_ctime_pointer(char *result);
time_t calendar_conversion_time(uint32_t index);
void calendar_prepare_conversion(const time_t *timer, const struct tm *output);
bool calendar_observe_conversion(struct tm *result);
bool calendar_conversion_pointer(struct tm *result);
bool calendar_conversion_succeeded(void);
int32_t calendar_conversion_field(uint32_t index);
#endif
