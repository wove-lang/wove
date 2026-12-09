// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stdio.h>
#include "fixture.h"
// Reproduce the fixture oracle against the same actual native calls and initial slot.
static int observe(const char *label, const char *input, int base, int kind) {
    char original[] = "o!";
    char *old = (strchr)(original, 0);
    char *end = old;
    errno = 0;
    long value = strtol(input, &end, base);
    int error = errno;
    int result;
    // Unsupported-base slots are deliberately never evaluated, including in diagnostic arguments.
    if (kind == 4) {
        printf("%s: value=%ld errno=%d end=unspecified-not-read\n", label, value, error);
        result = fixture_strtol_invalid(value, error, old, (const uint8_t *)input,
            (uint32_t)strlen(input) + 1, base);
    } else {
        printf("%s: value=%ld errno=%d end=%p input=%p old=%p null=%d\n", label, value, error,
            (void *)end, (const void *)input, (void *)old, end == NULL);
        result = fixture_strtol_observe(value, error, end, old, (const uint8_t *)input,
            (uint32_t)strlen(input) + 1, base, kind);
    }
    printf("%s: fixture oracle=%d\n", label, result);
    return result == 42 ? 0 : 1;
}
// Keep valid conversion, no conversion, range and both unsupported bases distinguishable.
int main(void) {
    char large[64];
    memset(large, '9', 63);
    large[63] = 0;
    int failed = 0;
    failed |= observe("prefix", "42x", 10, 1);
    failed |= observe("no-conversion", "x", 10, 2);
    failed |= observe("range", large, 10, 3);
    failed |= observe("base-one", "42x", 1, 4);
    failed |= observe("base-thirty-seven", "42x", 37, 4);
    return failed;
}
