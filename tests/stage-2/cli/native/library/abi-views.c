/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_PUBLIC_HEADER
#define WOVE_PUBLIC_HEADER "libhistogram.h"
#endif
#include WOVE_PUBLIC_HEADER

/* Keep internal view machinery and the other library's export out of this header. */
enum { Answer = 1, wvrt_slice = 1, wvrt_c_export_validate = 1 };

/* Require exact signed status and pointer/count prototypes independently of C spelling. */
int main(void) {
    int32_t (*histogram)(const uint8_t *, size_t, uint8_t *, size_t) = byte_histogram;
    int32_t (*words)(const uint32_t *, size_t, uint32_t, uint32_t *, size_t, uint32_t *) = bias_words;
    WvrtCStatus status = WVRT_C_EXPORT_OK;
    (void)histogram;
    (void)words;
    (void)status;
    return 42;
}
