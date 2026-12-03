/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_PUBLIC_HEADER
#define WOVE_PUBLIC_HEADER "libscalars.h"
#endif
#include WOVE_PUBLIC_HEADER

/* A native declaration clash detects leaked private or unrelated public members. */
enum { private_trip = 1, hidden_test = 1, scale = 1, WvrtCStatus = 1,
       byte_histogram = 1, wvrt_slice = 1, wvrt_c_export_validate = 1 };

/* Exact function-pointer assignments validate all original C prototypes through Clang. */
int main(void) {
    int32_t (*answer)(void) = Answer;
    int32_t (*twice)(int32_t) = Double;
    double (*half)(double) = Half;
    void (*reset)(void) = Reset;
    bool (*mix)(int8_t, uint8_t, int16_t, uint16_t, int32_t, uint32_t,
                int64_t, uint64_t, float, double, bool) = Mix;
    reset();
    /* Retain every original fixed-width, Boolean and floating ABI observation. */
    if (!mix(-8, 8, -16, 16, -32, 32, -64, 64, 3.25f, 42.5, true)
            || mix(-8, 8, -16, 16, -32, 32, -64, 64, 3.25f, 42.5, false)
            || half(85.0) != 42.5) { return 1; }
    return answer() + twice(1) - 1;
}
