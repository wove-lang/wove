/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_LOCAL_NATIVE_ALIAS_H
#define WOVE_LOCAL_NATIVE_ALIAS_H
#include "named-alias.h"
typedef _Bool AliasFlag;
typedef float AliasFloat;
typedef double AliasDouble;
typedef long double AliasWide;
/* Return a native integer value without supplying its eventual local storage. */
static inline AliasWord alias_local_word(void) { return 42; }
/* Return the existing native boolean scalar representation. */
static inline AliasFlag alias_local_flag(void) { return 1; }
/* Return a native single-precision value. */
static inline AliasFloat alias_local_float(void) { return 42.0f; }
/* Return a native double-precision value. */
static inline AliasDouble alias_local_double(void) { return 42.0; }
/* Return the target's already supported native long-double value. */
static inline AliasWide alias_local_wide(void) { return 42.0L; }
/* Require the alias to name the original boolean object and value. */
static inline int32_t alias_flag_check(const AliasFlag *alias, const AliasFlag *original) { return alias == original && *alias ? 42 : 1; }
/* Preserve the already accepted single-precision alias's original address. */
static inline int32_t alias_float_check(const AliasFloat *alias, const AliasFloat *original) { return alias == original && *alias == 42.0f ? 42 : 1; }
/* Preserve the already accepted double-precision alias's original address. */
static inline int32_t alias_double_check(const AliasDouble *alias, const AliasDouble *original) { return alias == original && *alias == 42.0 ? 42 : 1; }
/* Preserve the already accepted long-double alias's original address. */
static inline int32_t alias_wide_check(const AliasWide *alias, const AliasWide *original) { return alias == original && *alias == 42.0L ? 42 : 1; }
/* Mutate only through the original explicitly exclusive native reference. */
static inline void alias_word_write(AliasWord *value) { *value = 0; }
#endif
