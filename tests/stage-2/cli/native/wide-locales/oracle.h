// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stdbool.h>
#include "user.h"

_Static_assert(_Generic(WEOF, wint_t: 1, default: 0), "WEOF retains wint_t");
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswalnum_l), int (*)(wint_t, locale_t)), "iswalnum_l prototype");
// Compare the exact native result in the same independent C locale.
static inline bool oracle_iswalnum_l(wint_t input, locale_t locale, int actual) { return actual == iswalnum_l(input, locale); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswalpha_l), int (*)(wint_t, locale_t)), "iswalpha_l prototype");
// Compare the exact native result in the same independent C locale.
static inline bool oracle_iswalpha_l(wint_t input, locale_t locale, int actual) { return actual == iswalpha_l(input, locale); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswblank_l), int (*)(wint_t, locale_t)), "iswblank_l prototype");
// Compare the exact native result in the same independent C locale.
static inline bool oracle_iswblank_l(wint_t input, locale_t locale, int actual) { return actual == iswblank_l(input, locale); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswcntrl_l), int (*)(wint_t, locale_t)), "iswcntrl_l prototype");
// Compare the exact native result in the same independent C locale.
static inline bool oracle_iswcntrl_l(wint_t input, locale_t locale, int actual) { return actual == iswcntrl_l(input, locale); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswdigit_l), int (*)(wint_t, locale_t)), "iswdigit_l prototype");
// Compare the exact native result in the same independent C locale.
static inline bool oracle_iswdigit_l(wint_t input, locale_t locale, int actual) { return actual == iswdigit_l(input, locale); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswgraph_l), int (*)(wint_t, locale_t)), "iswgraph_l prototype");
// Compare the exact native result in the same independent C locale.
static inline bool oracle_iswgraph_l(wint_t input, locale_t locale, int actual) { return actual == iswgraph_l(input, locale); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswlower_l), int (*)(wint_t, locale_t)), "iswlower_l prototype");
// Compare the exact native result in the same independent C locale.
static inline bool oracle_iswlower_l(wint_t input, locale_t locale, int actual) { return actual == iswlower_l(input, locale); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswprint_l), int (*)(wint_t, locale_t)), "iswprint_l prototype");
// Compare the exact native result in the same independent C locale.
static inline bool oracle_iswprint_l(wint_t input, locale_t locale, int actual) { return actual == iswprint_l(input, locale); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswpunct_l), int (*)(wint_t, locale_t)), "iswpunct_l prototype");
// Compare the exact native result in the same independent C locale.
static inline bool oracle_iswpunct_l(wint_t input, locale_t locale, int actual) { return actual == iswpunct_l(input, locale); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswspace_l), int (*)(wint_t, locale_t)), "iswspace_l prototype");
// Compare the exact native result in the same independent C locale.
static inline bool oracle_iswspace_l(wint_t input, locale_t locale, int actual) { return actual == iswspace_l(input, locale); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswupper_l), int (*)(wint_t, locale_t)), "iswupper_l prototype");
// Compare the exact native result in the same independent C locale.
static inline bool oracle_iswupper_l(wint_t input, locale_t locale, int actual) { return actual == iswupper_l(input, locale); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswxdigit_l), int (*)(wint_t, locale_t)), "iswxdigit_l prototype");
// Compare the exact native result in the same independent C locale.
static inline bool oracle_iswxdigit_l(wint_t input, locale_t locale, int actual) { return actual == iswxdigit_l(input, locale); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&towlower_l), wint_t (*)(wint_t, locale_t)), "towlower_l prototype");
// Compare the exact native result in the same independent C locale.
static inline bool oracle_towlower_l(wint_t input, locale_t locale, wint_t actual) { return actual == towlower_l(input, locale); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&towupper_l), wint_t (*)(wint_t, locale_t)), "towupper_l prototype");
// Compare the exact native result in the same independent C locale.
static inline bool oracle_towupper_l(wint_t input, locale_t locale, wint_t actual) { return actual == towupper_l(input, locale); }

#ifdef __APPLE__
_Static_assert(__builtin_types_compatible_p(__typeof__(&btowc_l), wint_t (*)(int, locale_t)), "btowc_l prototype");
// Compare the exact native result in the same independent C locale.
static inline bool oracle_btowc_l(int input, locale_t locale, wint_t actual) { return actual == btowc_l(input, locale); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&wctob_l), int (*)(wint_t, locale_t)), "wctob_l prototype");
// Compare the exact native result in the same independent C locale.
static inline bool oracle_wctob_l(wint_t input, locale_t locale, int actual) { return actual == wctob_l(input, locale); }
#endif
