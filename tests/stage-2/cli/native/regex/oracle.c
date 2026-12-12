/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "oracle.h"
#include <stdlib.h>
#include <string.h>
#undef regcomp
#undef regerror
#undef regfree
#undef regexec
static uint32_t attempts, releases, errors, selectors;
static uint32_t expected_attempts, expected_releases, expected_errors;
static uint32_t executions, execution_effects, expected_executions, expected_execution_effects;
enum fixture_finish_policy { FIXTURE_CLEANUP_COMPLETE, FIXTURE_GUARD_REFUSAL };
static enum fixture_finish_policy finish_policy;
static const uint8_t *execution_input;
static uint8_t execution_bytes[32];
static size_t execution_width, execution_count, execution_capacity;
static regmatch_t *execution_matches;
static int execution_flags;
static const uint8_t *original;
static size_t original_width;
static int original_flags;
static uint8_t original_bytes[32];
enum fixture_owner_state { FIXTURE_UNUSED, FIXTURE_FAILED, FIXTURE_LIVE, FIXTURE_RELEASED };
struct fixture_owner { regex_t *pointer; enum fixture_owner_state state; uint32_t successes, releases; int flags; };
static struct fixture_owner owners[3];
/* Track each observed native object independently, including failure/retry and address reuse. */
static struct fixture_owner *fixture_owner(regex_t *pointer) {
 /* Existing native identities retain their own lifecycle ledger. */
 for (size_t i = 0; i < sizeof owners / sizeof owners[0]; ++i) {
  if (owners[i].state != FIXTURE_UNUSED && owners[i].pointer == pointer) { return &owners[i]; }
 }
 /* Three authored compilation calls bound the fixture's distinct native addresses. */
 for (size_t i = 0; i < sizeof owners / sizeof owners[0]; ++i) {
  if (owners[i].state == FIXTURE_UNUSED) { owners[i].pointer = pointer; return &owners[i]; }
 }
 abort();
}

/* Observe cleanup after the Wove main has released all successful objects. */
static void fixture_complete(void) {
 uint32_t remaining = 0;
 /* Successful returns release every object; an exact expected guard refusal leaves its one live original owner. */
 for (size_t i = 0; i < sizeof owners / sizeof owners[0]; ++i) {
  if (owners[i].state == FIXTURE_LIVE) { ++remaining; }
  if (owners[i].successes != owners[i].releases + (owners[i].state == FIXTURE_LIVE ? 1u : 0u)) { abort(); }
 }
 /* Refusal exits retain exactly their one initialized owner; normal completion retains none. */
 if ((finish_policy == FIXTURE_CLEANUP_COMPLETE && remaining != 0) ||
  (finish_policy == FIXTURE_GUARD_REFUSAL && remaining != 1)) { abort(); }
 if (attempts != expected_attempts || releases != expected_releases || errors != expected_errors || selectors != expected_attempts || executions != expected_executions || execution_effects != expected_execution_effects) { abort(); }
}
/* Configure one process-owned observation across every emitted native translation unit. */
void fixture_configure(uint32_t expected_calls, uint32_t expected_drops, uint32_t expected_diagnostics) {
 expected_attempts = expected_calls; expected_releases = expected_drops; expected_errors = expected_diagnostics;
 if (atexit(fixture_complete) != 0) { abort(); }
}
/* Record the actual caller storage and all native selector bits before each compilation. */
void fixture_pattern(const uint8_t *input, size_t width, int flags) {
 if (width > sizeof original_bytes) { abort(); }
 original = input; original_width = width; original_flags = flags;
 memcpy(original_bytes, input, width);
}
/* An effectful final actual proves native flags are captured exactly once. */
int fixture_flags(int flags) { ++selectors; return flags; }
/* Verify signed sentinel transport and the target's public native record layout. */
bool fixture_match(const regmatch_t *match) { return match->rm_so == (regoff_t)-1 && match->rm_eo == (regoff_t)7; }
/* Forward all real operands unchanged, comparing the original pointer and bytes on both sides. */
int fixture_regcomp(regex_t *preg, const char *pattern, int flags) {
 if ((const void *)pattern != (const void *)original || flags != original_flags || memcmp(pattern, original_bytes, original_width) != 0) { abort(); }
 struct fixture_owner *owner = fixture_owner(preg);
 if (owner->state == FIXTURE_LIVE) { abort(); }
 ++attempts;
 int result = regcomp(preg, pattern, flags);
 owner->state = result == 0 ? FIXTURE_LIVE : FIXTURE_FAILED;
 if (result == 0) { ++owner->successes; owner->flags = flags; }
 if (memcmp(pattern, original_bytes, original_width) != 0) { abort(); }
 return result;
}
/* Preserve the native selector, nullable object/output, capacity and complete result. */
size_t fixture_regerror(int error, const regex_t *preg, char *output, size_t capacity) {
 /* Refusal controls must never reach an invalid native output pointer. */
 if (output == NULL && capacity != 0) { abort(); }
 ++errors;
 return regerror(error, preg, output, capacity);
}
/* Count each successful native cleanup without substituting a destructor. */
void fixture_regfree(regex_t *preg) {
 struct fixture_owner *owner = fixture_owner(preg);
 if (owner->state != FIXTURE_LIVE) { abort(); }
 owner->state = FIXTURE_RELEASED; ++owner->releases; ++releases;
 regfree(preg);
}

/* Observe native entries and final-actual effects independently, including deliberate pre-entry refusals. */
void fixture_exec_expect(uint32_t calls, uint32_t effects) {
 expected_executions = calls; expected_execution_effects = effects;
}

/* The refusal path proves a guard stopped one live resource before native entry; it does not pretend scope cleanup ran. */
void fixture_expect_refusal(void) { finish_policy = FIXTURE_GUARD_REFUSAL; }

/* Retain only fixture-owned live backing and every original execution operand before the next native call. */
void fixture_execution(const uint8_t *input, size_t width, size_t count, regmatch_t *matches, size_t capacity, int flags) {
 if (width > sizeof execution_bytes) { abort(); }
 execution_input = input; execution_width = width; execution_count = count;
 execution_matches = matches; execution_capacity = capacity; execution_flags = flags;
 memcpy(execution_bytes, input, width);
}

/* Exactly one final actual supplies all original native execution bits. */
int fixture_exec_flags(int flags) { ++execution_effects; return flags; }

/* Guard fixture refusals before libc, then forward every real native operand and result unchanged. */
int fixture_regexec(const regex_t *preg, const char *input, size_t count, regmatch_t *matches, int flags) {
 struct fixture_owner *owner = fixture_owner((regex_t *)preg);
 if (owner->state != FIXTURE_LIVE || (const void *)input != (const void *)execution_input || count != execution_count || matches != execution_matches || flags != execution_flags || memcmp(input, execution_bytes, execution_width) != 0) { abort(); }
 /* A missing or undersized output must never reach an invalid libc write if a Wove guard regresses. */
 if ((owner->flags & REG_NOSUB) == 0 && count > execution_capacity) { abort(); }
#if defined(REG_STARTEND)
 /* The native input record is independent of count and NOSUB; do not read either field before its known capacity. */
 if ((flags & REG_STARTEND) != 0) {
  if (matches == NULL || execution_capacity < 1) { abort(); }
  regoff_t first = matches[0].rm_so, last = matches[0].rm_eo;
  if (first < 0 || last < first || last > (regoff_t)execution_width) { abort(); }
 }
#endif
 ++executions;
 int result = regexec(preg, input, count, matches, flags);
 if (memcmp(input, execution_bytes, execution_width) != 0) { abort(); }
 return result;
}
