/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_WIDE_INTEGER_UNAVAILABLE_SETUP_H
#define WOVE_WIDE_INTEGER_UNAVAILABLE_SETUP_H
#include "user.h"
/* Provide an ordinary nullable locale setup without requiring a hidden locale_t spelling in strict ISO headers. */
static inline void *wide_availability_locale(void) {
    /* Real lifecycle declarations accompany the public category masks; absent setup returns no owner. */
#if defined(LC_CTYPE_MASK) && defined(LC_NUMERIC_MASK)
    return newlocale(LC_CTYPE_MASK | LC_NUMERIC_MASK, "C", (locale_t)0);
#else
    return (void *)0;
#endif
}
#endif
