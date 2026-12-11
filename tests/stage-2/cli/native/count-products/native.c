// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "native.h"
#include <stdio.h>
static unsigned width_calls;

// Observe the original native count address without retaining a pointer or granting Wove pointer authority.
uintptr_t count_identity(const size_t *count) { return (uintptr_t)count; }

// Make actual WIDTH argument evaluation observable and keep it separate from bounds metadata reads.
size_t count_width(void) { ++width_calls; putchar('W'); return 2; }

// Supply the actual native maximum, independently of Wove scalar spelling or width guesses.
size_t count_max(void) { return SIZE_MAX; }

// Read only the original shared subview, then mutate the real caller count beyond that view's length.
int count_read(const void *input, size_t *count, size_t width, uintptr_t identity) {
    const unsigned char *bytes = input;
    putchar('E');
    // The pointer and actual native width/count must remain exactly those authored by the caller.
    if ((uintptr_t)count != identity || *count != 2 || width != 2 || width_calls != 1) { return 1; }
    // Successful validation grants only the declared initial four-byte access.
    if (bytes[0] != 10 || bytes[3] != 13) { return 2; }
    *count = 102;
    return 42;
}

// Mutate within the initial product and shrink only the actual native count value.
int count_write(void *input, size_t *count, size_t width, uintptr_t identity) {
    unsigned char *bytes = input;
    putchar('E');
    // Compare the actual count pointer and arguments before observing or changing backing bytes.
    if ((uintptr_t)count != identity || *count != 2 || width != 2 || width_calls != 1) { return 3; }
    bytes[3] = 77;
    *count = 1;
    return 42;
}

// Two bounds share one count formal while DATA access and native parameter order remain independent.
int count_pair(size_t *count, const void *left, size_t width, void *right, uintptr_t identity) {
    const unsigned char *source = left;
    unsigned char *target = right;
    putchar('E');
    // Both product checks must use the original count, not a reconstructed by-value native argument.
    if ((uintptr_t)count != identity || *count != 2 || width != 2 || width_calls != 1) { return 4; }
    // Shared input and writable output use their own original subview pointers.
    if (source[0] != 10 || source[3] != 13 || target[0] != 20 || target[3] != 23) { return 5; }
    target[3] = source[3];
    *count = 102;
    return 42;
}

// Entry is observable so every invalid signed product must fail before this native operation.
int count_signed(const void *input, int64_t *count, int64_t width) {
    (void)input; (void)count; (void)width;
    putchar('E');
    return 42;
}

// Native MAX times zero is a valid zero extent in either factor order; no pointer is dereferenced.
int count_zero(const void *input, size_t *count, size_t width) {
    (void)input;
    putchar('E');
    return (*count == 0 || width == 0) ? 42 : 6;
}

// Preserve the existing mutable typed-array reference-count contract and actual count mutation.
int count_typed(unsigned char *input, size_t *count) {
    putchar('E');
    // Only the original two initialized bytes belong to this typed native operation.
    if (*count != 2) { return 7; }
    input[1] = 77;
    *count = 1;
    return 42;
}

// Existing by-value byte products retain their actual scalar operands without a reference snapshot.
int count_value(const void *input, size_t count, size_t width) {
    const unsigned char *bytes = input;
    putchar('E');
    return count == 2 && width == 2 && bytes[0] == 10 && bytes[3] == 13 ? 42 : 8;
}

// An absent optional typed DATA operand does not create an earlier COUNT observation for the later present byte bound.
int count_optional_pair(unsigned char *unused, const void *input, size_t *count, size_t width) {
    const unsigned char *bytes = input;
    putchar('E');
    // Preserve the actual optional pointer, original initialized count and independent shared byte input.
    if (unused != NULL || *count != 2 || width != 2 || bytes[3] != 13) { return 9; }
    *count = 1;
    return 42;
}

// Shared typed DATA retains its subview and original count pointer, including zero and exact extents.
int count_typed_read(const unsigned char *input, size_t *count, uintptr_t identity) {
    putchar('E');
    // Observe only the declared initial elements and never modify shared DATA.
    if ((uintptr_t)count != identity || (*count != 0 && *count != 2)) { return 10; }
    // A zero extent permits no element access even when the pointer is present.
    if (*count == 2 && (input[0] != 10 || input[1] != 11)) { return 11; }
    *count = 102;
    return 42;
}

// Invalid signed typed extents must trap before the observable native entry.
int count_typed_signed(const unsigned char *input, int64_t *count) {
    (void)input; (void)count;
    putchar('E');
    return 42;
}

// A scoped result forces complete ordered argument provenance while retaining only shared DATA.
const void *count_typed_result(const unsigned char *input, size_t *count, size_t width, uintptr_t identity) {
    putchar('E');
    // Keep every original native operand and initial typed extent observable without lending COUNT to the result.
    if ((uintptr_t)count != identity || *count != 2 || width != sizeof(*input) || input[0] != 10 || input[1] != 11) { return NULL; }
    *count = 102;
    return input;
}
