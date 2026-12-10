// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "native.h"
static unsigned char *original;
static uint32_t original_count;
static bool original_value;
static uint32_t starts, ends, counts, calls, order;

// A large native-width seed also detects accidental u32 narrowing on wide targets.
uintptr_t seed_word(void) { return (uintptr_t)UINT64_C(4294967338); }
// Supply an exact native floating alias without requiring any new conversion surface.
double seed_real(void) { return 13.5; }
// Exercise the already supported complete native-record address independently of scalar aliases.
struct ScalarRecord seed_record(void) { struct ScalarRecord result = {seed_word()}; return result; }

// Remember the exact original destination; no scalar input address survives the native call.
static void *write_result(bool matches, unsigned char *output, uint32_t count) {
 original = output;
 original_value = matches;
 original_count = count;
 // A zero count touches no element and preserves the actual native pointer representation.
 if (count != 0) { output[0] = matches ? 42 : 0; }
 return output;
}

// The read is synchronous; only the distinct caller output is returned and retained.
void *alias_word(const uintptr_t *word, unsigned char *output, uint32_t count) {
 ++calls;
 order = order * 10 + 4;
 return write_result(*word == seed_word(), output, count);
}
// Preserve the standard library's nominal time_t scalar reference without a ctime_r-specific function.
void *alias_time(const time_t *word, unsigned char *output, uint32_t count) {
 return write_result(*word == (time_t)0, output, count);
}
// Builtin scalar storage uses the same original-root mechanism as native aliases.
void *alias_i32(const int32_t *word, unsigned char *output, uint32_t count) {
 return write_result(*word == 42, output, count);
}
// Native floating categories retain their exact observed representation and readonly root.
void *alias_real(const double *word, unsigned char *output, uint32_t count) {
 return write_result(*word == 13.5, output, count);
}
// The native-record reference control remains on its pre-existing producer path.
void *alias_record(const struct ScalarRecord *word, unsigned char *output, uint32_t count) {
 return write_result(word->value == seed_word(), output, count);
}
// A by-value scalar keeps the same original output and supplies the earlier successful control.
void *alias_value(uintptr_t word, unsigned char *output, uint32_t count) {
 return write_result(word == seed_word(), output, count);
}
// Reversing argument order remains valid without changing either actual native operand.
void *alias_reversed(unsigned char *output, uint32_t count, const uintptr_t *word) {
 return write_result(*word == seed_word(), output, count);
}
// A later unrelated retained-result call must not change this preceding void call's validity.
void write_word(const uintptr_t *word, unsigned char *output, uint32_t count) {
 (void)write_result(*word == seed_word(), output, count);
}
// This valid native function makes conflicting mutation in a later actual operand explicit.
uint32_t touch_word(uintptr_t *word) { *word = 0; return 1; }
// Observe opaque identity without borrowing the destination again in Wove.
bool cursor_matches(void *cursor, uint32_t count) { return original_value && cursor == original && count == original_count; }
// Record the actual lower range endpoint evaluation.
uint32_t next_start(void) { ++starts; order = order * 10 + 1; return 1; }
// Record the actual upper range endpoint evaluation.
uint32_t next_end(void) { ++ends; order = order * 10 + 2; return 3; }
// Record the actual native count evaluation.
uint32_t next_count(void) { ++counts; order = order * 10 + 3; return 1; }
// Require the original ordered operands and native consumer exactly once.
bool evaluated_once(void) { return starts == 1 && ends == 1 && counts == 1 && calls == 1 && order == 1234; }
