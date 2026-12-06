/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_STDCKDINT_ORACLE_H
#define WOVE_STDCKDINT_ORACLE_H
#include <stdbool.h>
#include <stdint.h>
#include <stdckdint.h>

/* Compare the header version without assigning it a synthetic implementation version. */
static inline bool fixture_version(long value) {
    return value == __STDC_VERSION_STDCKDINT_H__;
}

/* Independently execute each signed or representable unsigned case through the real native header. */
static inline bool fixture_signed(int32_t step, int64_t actual, bool reported) {
    /* The writable result and the two operands have independent native integer types. */
    if (step == 0) {
        int8_t output = 0;
        bool overflow = ckd_add(&output, (int64_t)-1, (uint32_t)2);
        return output == actual && overflow == reported;
    }
    /* A narrow unsigned result receives the native wrapped value on overflow. */
    if (step == 1) {
        uint8_t output = 0;
        bool overflow = ckd_add(&output, (uint16_t)250, (uint32_t)10);
        return output == actual && overflow == reported;
    }
    /* Mathematical cancellation must precede conversion to the signed result type. */
    if (step == 2) {
        int64_t output = 0;
        bool overflow = ckd_add(&output, UINT64_MAX, INT64_MIN);
        return output == actual && overflow == reported;
    }
    /* Multiplication preserves a signed narrow operand beside a wider unsigned operand. */
    if (step == 3) {
        int16_t output = 0;
        bool overflow = ckd_mul(&output, (int8_t)-7, (uint32_t)6);
        return output == actual && overflow == reported;
    }
    /* Unsigned subtraction reports the negative mathematical result as overflow. */
    if (step == 4) {
        uint16_t output = 0;
        bool overflow = ckd_sub(&output, (uint8_t)2, (int32_t)5);
        return output == actual && overflow == reported;
    }
    /* Signed underflow is handled by the checked native operation rather than ordinary C arithmetic. */
    if (step == 5) {
        int32_t output = 0;
        bool overflow = ckd_sub(&output, INT32_MIN, (uint8_t)1);
        return output == actual && overflow == reported;
    }
    /* A native alias result retains its selected long representation and identity. */
    if (step == 7) {
        long output = 0;
        bool overflow = ckd_add(&output, 40L, (int32_t)2);
        return output == actual && overflow == reported;
    }
    return false;
}

/* Keep the full unsigned result outside a signed comparison carrier. */
static inline bool fixture_unsigned(uint64_t actual, bool reported) {
    uint64_t output = 0;
    bool overflow = ckd_mul(&output, UINT64_MAX, (uint8_t)2);
    return output == actual && overflow == reported;
}
#endif
