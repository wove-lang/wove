/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#ifndef WOVE_FIXED_LANGINFO_FIXTURE_H
#define WOVE_FIXED_LANGINFO_FIXTURE_H
#include_next <langinfo.h>

/* Keep the native function and ABI present while varying just its fixed operand. */
#if defined(FIXTURE_MISSING)
#undef CODESET
#define CODESET FIXTURE_UNDEFINED_ITEM
#elif defined(FIXTURE_WRONG_TYPE)
#undef CODESET
#define CODESET "wrong"
#elif defined(FIXTURE_NONCONSTANT)
extern nl_item fixture_runtime_item;
#undef CODESET
#define CODESET fixture_runtime_item
#endif
#endif
