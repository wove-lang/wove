// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "cursor-native.h"
enum fixture_order_event { FixtureIndex, FixtureCount };
static enum fixture_order_event fixture_order[2];
static unsigned fixture_order_count;
// Keep one native event ledger across generated modules and translation units.
static void fixture_event(enum fixture_order_event event) {
    if (fixture_order_count < 2) fixture_order[fixture_order_count] = event;
    ++fixture_order_count;
}
// Begin one independent once-only index and following-operand observation.
void fixture_order_reset(void) { fixture_order_count = 0; }
// Select the guarded middle element and retain its actual evaluation event.
uint32_t fixture_index(void) { fixture_event(FixtureIndex); return 1; }
// Supply the actual original native count after the output address is checked.
size_t fixture_later_count(void) { fixture_event(FixtureCount); return 1; }
// Observe exact order and multiplicity without depending on generated module grouping.
bool fixture_ordered(void) { return fixture_order_count == 2 && fixture_order[0] == FixtureIndex && fixture_order[1] == FixtureCount; }
// Exercise an unrelated native integer alias followed by an original scoped source.
bool fixture_number_cursor(NativeNumber *value, const char *source, uint32_t unit) {
    return (source == NULL || source[0] == 'A') && fixture_number(value, unit);
}
// Exercise the independent native floating category through the same actual pointer contract.
bool fixture_real_cursor(NativeReal *value, const char *source, uint32_t unit) {
    return (source == NULL || source[0] == 'A') && fixture_real(value, unit);
}
// Keep both exact native WChar operands for a genuine shared/exclusive overlap refusal.
bool fixture_wide_pair(wchar_t *value, const wchar_t *source) { *value = *source; return true; }
// An out-of-bounds output address must fail before entering native code.
int fixture_scalar_forbidden(wchar_t *value, const char *source) {
    (void)value; (void)source;
    fputs("forbidden native entry\n", stderr);
    return 42;
}
// Bounds must also precede evaluation of this later native operand.
const char *fixture_forbidden_source(const char *source) {
    fputs("forbidden later operand\n", stderr);
    return source;
}
