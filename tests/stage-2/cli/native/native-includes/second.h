/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
/* A duplicate include in one native context must be deduplicated by the shared include plan. */
#ifdef WOVE_NATIVE_SECOND
#error "duplicate native prerequisite"
#endif
#define WOVE_NATIVE_SECOND 1
typedef int NativeToken;
