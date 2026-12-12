/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "oracle.h"
#include <stdlib.h>
#include <string.h>
#undef regcomp
#undef regerror
#undef regfree
static uint32_t attempts, releases, errors, selectors;
static uint32_t expected_attempts, expected_releases, expected_errors;
static const uint8_t *original;
static size_t original_width;
static int original_flags;
static uint8_t original_bytes[32];
enum fixture_owner_state { FIXTURE_UNUSED, FIXTURE_FAILED, FIXTURE_LIVE, FIXTURE_RELEASED };
struct fixture_owner { regex_t *pointer; enum fixture_owner_state state; uint32_t successes, releases; };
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
 /* Every successful original object must be released once; failures create no obligation. */
 for (size_t i = 0; i < sizeof owners / sizeof owners[0]; ++i) {
  if (owners[i].state == FIXTURE_LIVE || owners[i].successes != owners[i].releases) { abort(); }
 }
 if (attempts != expected_attempts || releases != expected_releases || errors != expected_errors || selectors != expected_attempts) { abort(); }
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
 if (result == 0) { ++owner->successes; }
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
