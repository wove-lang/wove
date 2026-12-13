// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "imported-api.h"
#include "imported-values.h"
static size_t limit_value = 1;
static unsigned int limit_reads;
// Make each actual bound evaluation observable without changing the native call.
size_t fixture_live_limit(void) { ++limit_reads; return limit_value; }
// A later actual changes the value before native argument preparation completes.
int fixture_select(unsigned int count) { limit_value = count; return 7; }
// Keep the read counter independent from the current bound expression.
unsigned int fixture_reads(void) { return limit_reads; }
// Write the original prefix, retaining the native token and explicit null query.
int fixture_fill(char *output, int token) {
    if (token != 7) { return 90; }
    if (output == NULL) { return 42; }
    // The Wove capacity guard must execute before these original native writes.
    for (size_t i = 0; i < limit_value; ++i) { output[i] = (char)(65 + limit_value); }
    return 42;
}
// Lexical/private constants shadow a module macro without evaluating that macro.
int fixture_fill_one(char *output) { if (limit_reads != 0) { return 91; } output[0] = 42; return 42; }
