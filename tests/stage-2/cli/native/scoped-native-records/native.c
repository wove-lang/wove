// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "native.h"
#include <errno.h>
static struct TestRecord *expected_pointer;
static int expected_errno;
static struct TestRecord *expected_output;
static int64_t expected_value;
static uint32_t conversions;

// Supply an initialized native scalar without constructing it through a substitute Wove type.
int64_t record_seed_number(void) { return 42; }

// Supply a defined error input for this unrelated fixture only.
int64_t record_seed_bad(void) { return -1; }

// Reset only the fixture-visible conversion counter.
void record_reset_count(void) { conversions = 0; }

// Observe exact native calls as part of this fixture's external behavior.
uint32_t record_count(void) { return conversions; }

// Supply complete original native record storage for the mutable operand.
struct TestRecord record_seed_output(void) {
 struct TestRecord result = {0, 7};
 return result;
}

// Return the actual caller record pointer or native null while mutating that same output.
struct TestRecord *record_convert(const int64_t *number, struct TestRecord *output) {
 ++conversions;
 expected_output = output;
 expected_value = *number;
 output->value = *number;
 output->marker = 19;
 expected_pointer = *number < 0 ? NULL : output;
 errno = *number < 0 ? ERANGE : EDOM;
 expected_errno = errno;
 return expected_pointer;
}

// Observe the exact native pointer/null and errno without giving Wove pointee authority.
bool record_observe(struct TestRecord *result) {
 return result == expected_pointer && errno == expected_errno &&
  expected_output->value == expected_value && expected_output->marker == 19;
}

// Check the independent snapshot while mutating the original caller record.
int32_t record_pair(struct TestRecord *output, struct TestRecord snapshot) {
 output->marker = 11;
 return snapshot.value == 0 && snapshot.marker == 7 ? 42 : 1;
}
// Read a pre-evaluated scalar field and mutate only the original output.
int32_t record_pair_field(struct TestRecord *output, uint32_t marker) {
 output->marker = 11;
 return marker == 7 ? 42 : 1;
}

// A real readonly record pointer does not acquire the new mutable-source result role.
const struct TestRecord *record_const(const struct TestRecord *output) { return output; }

// A by-value record supplies no caller storage even when the native result is null.
struct TestRecord *record_value(struct TestRecord output) { (void)output; return NULL; }

// An absent optional record has no original storage lease for a declared-from result.
struct TestRecord *record_optional(const int64_t *number, struct TestRecord *output) {
 // This fixture accepts null, independently of whether Wove supports it as a result source.
 if (output == NULL) { errno = EINVAL; return NULL; }
 return record_convert(number, output);
}

// Native alias-slot publication keeps its separate existing readonly source contract.
void record_publish(struct TestRecord *source, struct TestRecord **result) { *result = source; }
