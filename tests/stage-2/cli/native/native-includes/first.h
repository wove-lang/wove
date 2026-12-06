/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* The authored prerequisite must precede this header in every selected native context. */
#ifndef WOVE_NATIVE_SECOND
#error "native prerequisite must precede first.h"
#endif
/* Exercise the exact scalar supplied by the preceding native header. */
static inline int answer(NativeToken value) { return value + 1; }
