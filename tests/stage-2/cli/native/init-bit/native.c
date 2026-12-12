/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "native.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int mode;
static unsigned attempts, drops, effects, captures, identities;
static unsigned char active[8];
static const char *original_source;
static struct bit_record *original_records;

/* The single native translation unit observes effects and object cleanup across Wove module boundaries. */
static void report(void) { printf("attempts=%u drops=%u effects=%u captures=%u\n", attempts, drops, effects, captures); }

/* Only runtime fixture selection is parsed here; no native constant is interpreted by the compiler. */
int32_t bit_case(const char *text) { return (int32_t)strtol(text, NULL, 10); }

/* Retain a selected bit beyond uint64_t plus unrelated original native bits. */
bit_flags bit_make_flags(int32_t set) { return (set ? BIT_IGNORE : 0) | 3; }

/* Observe exactly-once original native selector evaluation. */
bit_flags bit_capture_flags(bit_flags flags) { ++captures; return flags; }

/* A positive count outside both descriptor and uint64_t domains remains genuine native argument data. */
bit_count bit_size(int32_t selected) {
 if (selected == 2 || selected == 17) { return 0; }
 if (selected == 3 || selected == 7 || selected == 12) { return 1; }
 return ((bit_count)1 << 100) + 7;
}

/* Native layout initialization keeps surrounding records available as guards. */
struct bit_record bit_value(int32_t position) { return position == 1 ? (struct bit_record){2, 4} : (struct bit_record){71, 79}; }

/* Register only fixture-owned backing and one process-exit observer before any deliberate refusal. */
void bit_setup(int32_t selected, const char *source, uint32_t length, struct bit_record *records) {
 if (length != 4 || atexit(report) != 0) { exit(93); }
 mode = selected; original_source = source; original_records = records;
}

/* The final native actual has an observable effect before selected extent validation. */
uint64_t bit_exec_flags(void) {
 ++effects;
 return mode == 1 || mode == 16 || mode == 17 || mode == 18 || mode == 19 ? BIT_EXTRA : (uint64_t)BIT_BOUND | BIT_EXTRA | ((uint64_t)1 << 60);
}

/* A later actual mutates the original native flags binding after the earlier by-value selector was captured. */
int32_t bit_flip(bit_flags *flags) { *flags = bit_make_flags(1); return 0; }

/* Preserve the native initializer's actual flags, failure status and per-resource destructor obligation. */
int32_t bit_init(struct bit_owner *owner, bit_flags flags, int32_t status) {
 ++attempts;
 if (owner->identity == 0) { owner->identity = ++identities; }
 if (owner->identity >= sizeof active || active[owner->identity]) { exit(91); }
 owner->flags = flags;
 if (status == 0) { active[owner->identity] = 1; }
 return status;
}

/* This independent unmarked initializer has identical native behavior and supplies no authored predicate evidence. */
int32_t bit_plain_init(struct bit_owner *owner, bit_flags flags, int32_t status) { return bit_init(owner, flags, status); }

/* Even a supported native mutation that happens to retain the bits must invalidate previously represented evidence. */
void bit_mutate(struct bit_owner *owner) { if (!active[owner->identity]) { exit(90); } owner->flags |= 2; }

/* Refuse deliberate invalid cases before touching native owner, record or source storage if Wove's guard regresses. */
int32_t bit_run(const struct bit_owner *owner, const char *source, bit_count count, struct bit_record *records, uint64_t flags) {
 if (mode == 2 || mode == 4 || mode == 5 || mode == 6 || mode == 11 || mode == 13 || mode == 14 || mode == 16 || mode == 18 || mode == 20) { exit(94); }
 if (source != original_source || count != bit_size(mode) || effects != 1 || captures != attempts || !active[owner->identity]) { return 81; }
 uint64_t expected_flags = mode == 1 || mode == 17 || mode == 19 ? BIT_EXTRA : (uint64_t)BIT_BOUND | BIT_EXTRA | ((uint64_t)1 << 60);
 if (flags != expected_flags) { return 82; }
 if ((mode == 1 || mode == 17) && records != NULL) { return 87; }
 if (mode == 19 && records != original_records + 1) { return 88; }
 if (original_records[0].low != 71 || original_records[2].high != 79) { return 83; }
 // A selected original input interval still reads one present record independently of native output suppression.
 if ((flags & BIT_BOUND) != 0) {
  if (records != original_records + 1 || records->low != 2 || records->high != 4 || memcmp(source, "abcd", 4) != 0) { return 84; }
 } else {
  if (strcmp(source, "a") != 0) { return 85; }
 }
 // Only the native successful initializer's unchanged flags determine actual output access.
 if ((owner->flags & BIT_IGNORE) == 0 && count != 0) {
  if (records != original_records + 1 || count != 1) { return 86; }
  records->low = 3; records->high = 4;
 }
 return 37;
}

/* The separately declared original-zero transport preserves the same full native function signature. */
int32_t bit_zero(const struct bit_owner *owner, const char *source, bit_count count, struct bit_record *records, uint64_t flags) { return bit_run(owner, source, count, records, flags); }

/* Each successful original object is released exactly once, including replacement and moved helper parameters. */
void bit_drop(struct bit_owner *owner) {
 if (owner->identity == 0 || !active[owner->identity]) { exit(92); }
 active[owner->identity] = 0; ++drops;
}
