/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_TEST_RECORD_RANGE_H
#define WOVE_TEST_RECORD_RANGE_H
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
__extension__ typedef __int128 range_offset;
__extension__ typedef unsigned __int128 range_count;
struct range_record { range_offset low; range_offset high; };
enum { RANGE_BIT = 0x40000000, RANGE_EXTRA = 2 };
#ifndef RANGE_ABSENT
#define RANGE_OPTION RANGE_BIT
#endif
static int range_mode;
static unsigned range_entries;
static unsigned range_effects;
static const char *range_original_source;
static struct range_record *range_original_records;

/* Report observable frontier effects even when a Wove runtime check stops native entry. */
static void range_report(void) { printf("entries=%u effects=%u\n", range_entries, range_effects); }

/* Parse only the fixture's runtime case selector; it never becomes a native flag contract. */
static inline int32_t range_case(const char *text) { return (int32_t)strtol(text, NULL, 10); }

/* Keep a full-width native count, including a positive value above uint64_t. */
static inline range_count range_size(int32_t mode) {
 if (mode == 3) { return (range_count)1 << 100; }
 if (mode == 1 || mode == 12 || mode == 15) { return mode == 12 ? 2 : 1; }
 return 0;
}

/* Construct one native value without narrowing its signed offset members. */
static inline struct range_record range_value(int32_t mode, int32_t position) {
 if (position != 1) { return (struct range_record){71, 79}; }
 /* Each case varies one interval boundary without changing the native field representation. */
 switch (mode) {
 case 4: case 16: case 19: return (struct range_record){-1, 4};
 case 5: return (struct range_record){3, 2};
 case 6: case 18: return (struct range_record){2, 5};
 case 7: return (struct range_record){2, (range_offset)1 << 100};
 case 8: return (struct range_record){(range_offset)1 << 100, (range_offset)1 << 100};
 case 9: return (struct range_record){4, 4};
 case 10: return (struct range_record){2, 2};
 default: return (struct range_record){2, 4};
 }
}

/* Register exactly the fixture-owned backing for pointer, guard and preservation observations. */
static inline void range_setup(int32_t mode, const char *source, uint32_t length, struct range_record *records) {
 if (length != 4 || atexit(range_report) != 0) { exit(93); }
 range_mode = mode;
 range_original_source = source;
 range_original_records = records;
}

/* The last actual has an observable effect before any selected field or extent validation. */
static inline uint64_t range_flags(void) {
 ++range_effects;
 if (range_mode == 18) { range_original_records[1].high = 4; }
 return (range_mode == 2 || range_mode == 14 || range_mode == 15 || range_mode == 16 || range_mode == 17)
  ? RANGE_EXTRA : (uint64_t)RANGE_BIT | RANGE_EXTRA | ((uint64_t)1 << 60);
}

/* A guarded forwarder refuses every deliberately invalid case before any invalid native read. */
static inline int32_t range_run(const char *source, range_count count, struct range_record *records, uint64_t flags) {
 ++range_entries;
 if (range_mode == 3 || (range_mode >= 4 && range_mode <= 8) || range_mode == 11 || range_mode == 12 || range_mode == 13 || range_mode == 15 || range_mode == 17) { exit(94); }
 if (source != range_original_source || count != range_size(range_mode) || range_effects != 1 || flags != (range_mode == 2 || range_mode == 14 || range_mode == 16 ? RANGE_EXTRA : (uint64_t)RANGE_BIT | RANGE_EXTRA | ((uint64_t)1 << 60))) { return 81; }
 if (range_mode == 14) { return records == NULL ? 37 : 82; }
 if (records != range_original_records + 1 || records[-1].low != 71 || records[1].high != 79) { return 83; }
#if defined(RANGE_OPTION)
 /* Only the declared available native range feature may inspect record offsets. */
 if ((flags & RANGE_BIT) != 0) {
  if (records->low < 0 || records->high < records->low || records->high > 4) { return 84; }
  if (memcmp(source, "abcd", 4) != 0) { return 85; }
 } else
#endif
 {
  if (strcmp(source, "a") != 0) { return 86; }
 }
 if (count != 0) { records->low = 3; records->high = 4; }
 return 37;
}
#endif
