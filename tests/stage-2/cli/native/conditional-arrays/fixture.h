// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef CONDITIONAL_ARRAY_FIXTURE_H
#define CONDITIONAL_ARRAY_FIXTURE_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#define COUNT_ZERO INT64_C(0)
#define UNSIGNED_ZERO UINT64_C(0)
#define UNSIGNED_HIGH (UINT64_C(1) << 32)
#define UNSIGNED_MAX UINT64_MAX
static uint32_t fixture_trace, fixture_calls;
static bool fixture_verbose;
static int64_t fixture_last_signed;
static uint64_t fixture_last_unsigned;
static size_t fixture_last_native;
// Reset process-local observations between independent accepted calls.
static inline void fixture_reset(void) { fixture_trace = 0; fixture_calls = 0; fixture_verbose = false; }
// Make argument effects observable before a fatal guard without inspecting generated C.
static inline void fixture_fatal(void) { fixture_reset(); fixture_verbose = true; }
// Observe once-only source order after an accepted call.
static inline uint32_t fixture_order(void) { return fixture_trace; }
// Observe target entry separately from argument evaluation.
static inline uint32_t fixture_entered(void) { return fixture_calls; }
// Preserve an original signed value while recording the first evaluated count.
static inline int64_t fixture_signed(int64_t value) { if (fixture_verbose) { puts("count"); } fixture_trace = fixture_trace * 10 + 1; return value; }
// Preserve a canonical unsigned value with all its high bits.
static inline uint64_t fixture_unsigned(uint64_t value) { if (fixture_verbose) { puts("count"); } fixture_trace = fixture_trace * 10 + 1; return value; }
// Preserve a size_t count without converting through a fixed-width domain.
static inline size_t fixture_native(size_t value) { if (fixture_verbose) { puts("count"); } fixture_trace = fixture_trace * 10 + 1; return value; }
// This later operand must execute before a failed count policy.
static inline int32_t fixture_tail(void) { if (fixture_verbose) { puts("tail"); } fixture_trace = fixture_trace * 10 + 2; return 2; }
// The benign target defines every NULL/count pair, so an incorrectly omitted guard cannot cause native undefined behavior.
static inline int32_t fixture_write(int32_t *output, int64_t count, int32_t tail) {
    (void)tail; fixture_last_signed = count; ++fixture_calls; fixture_trace = fixture_trace * 10 + 9;
    if (!output && count != 0) { puts("UNEXPECTED TARGET ENTRY"); }
    return output ? 17 : 23;
}
// Preserve the original unsigned argument even on a deliberately benign invalid relation.
static inline int32_t fixture_write_unsigned(int32_t *output, uint64_t count, int32_t tail) {
    (void)tail; fixture_last_unsigned = count; ++fixture_calls; fixture_trace = fixture_trace * 10 + 9;
    if (!output && count != 0) { puts("UNEXPECTED TARGET ENTRY"); }
    return output ? 17 : 23;
}
// Native-width counts use the same target-entry observation.
static inline int32_t fixture_write_native(int32_t *output, size_t count, int32_t tail) {
    (void)tail; fixture_last_native = count; ++fixture_calls; fixture_trace = fixture_trace * 10 + 9;
    if (!output && count != 0) { puts("UNEXPECTED TARGET ENTRY"); }
    return output ? 17 : 23;
}
// Do not dereference the string: the count guard must precede its temporary C-string preparation.
static inline int32_t fixture_string(int32_t *output, const char *input, int64_t count, int32_t tail) {
    (void)output; (void)input; (void)count; (void)tail; puts("UNEXPECTED TARGET ENTRY"); return 0;
}
// Observe original signed count values after present zero and positive calls.
static inline bool fixture_saw_signed(int64_t value) { return fixture_last_signed == value; }
// Observe the exact original native unsigned count.
static inline bool fixture_saw_unsigned(uint64_t value) { return fixture_last_unsigned == value; }
// Observe the exact original size_t count.
static inline bool fixture_saw_native(size_t value) { return fixture_last_native == value; }
// Supply a canonical size_t zero without a representation guess.
static inline size_t fixture_zero(void) { return 0; }
// Exercise high native bits in the pre-call guard.
static inline size_t fixture_max(void) { return SIZE_MAX; }
#endif
