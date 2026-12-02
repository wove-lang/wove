// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stdbool.h>
#include <wctype.h>
#include <wchar.h>

_Static_assert(_Generic(WEOF, wint_t: 1, default: 0), "WEOF retains wint_t");
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswalnum), int (*)(wint_t)), "iswalnum prototype");
// Compare the exact native result, including classifier values other than one.
static inline bool fixture_iswalnum(wint_t input, int actual) { return actual == iswalnum(input); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswalpha), int (*)(wint_t)), "iswalpha prototype");
// Compare the exact native result, including classifier values other than one.
static inline bool fixture_iswalpha(wint_t input, int actual) { return actual == iswalpha(input); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswblank), int (*)(wint_t)), "iswblank prototype");
// Compare the exact native result, including classifier values other than one.
static inline bool fixture_iswblank(wint_t input, int actual) { return actual == iswblank(input); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswcntrl), int (*)(wint_t)), "iswcntrl prototype");
// Compare the exact native result, including classifier values other than one.
static inline bool fixture_iswcntrl(wint_t input, int actual) { return actual == iswcntrl(input); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswdigit), int (*)(wint_t)), "iswdigit prototype");
// Compare the exact native result, including classifier values other than one.
static inline bool fixture_iswdigit(wint_t input, int actual) { return actual == iswdigit(input); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswgraph), int (*)(wint_t)), "iswgraph prototype");
// Compare the exact native result, including classifier values other than one.
static inline bool fixture_iswgraph(wint_t input, int actual) { return actual == iswgraph(input); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswlower), int (*)(wint_t)), "iswlower prototype");
// Compare the exact native result, including classifier values other than one.
static inline bool fixture_iswlower(wint_t input, int actual) { return actual == iswlower(input); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswprint), int (*)(wint_t)), "iswprint prototype");
// Compare the exact native result, including classifier values other than one.
static inline bool fixture_iswprint(wint_t input, int actual) { return actual == iswprint(input); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswpunct), int (*)(wint_t)), "iswpunct prototype");
// Compare the exact native result, including classifier values other than one.
static inline bool fixture_iswpunct(wint_t input, int actual) { return actual == iswpunct(input); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswspace), int (*)(wint_t)), "iswspace prototype");
// Compare the exact native result, including classifier values other than one.
static inline bool fixture_iswspace(wint_t input, int actual) { return actual == iswspace(input); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswupper), int (*)(wint_t)), "iswupper prototype");
// Compare the exact native result, including classifier values other than one.
static inline bool fixture_iswupper(wint_t input, int actual) { return actual == iswupper(input); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&iswxdigit), int (*)(wint_t)), "iswxdigit prototype");
// Compare the exact native result, including classifier values other than one.
static inline bool fixture_iswxdigit(wint_t input, int actual) { return actual == iswxdigit(input); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&towlower), wint_t (*)(wint_t)), "towlower prototype");
// Compare the exact native result, including classifier values other than one.
static inline bool fixture_towlower(wint_t input, wint_t actual) { return actual == towlower(input); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&towupper), wint_t (*)(wint_t)), "towupper prototype");
// Compare the exact native result, including classifier values other than one.
static inline bool fixture_towupper(wint_t input, wint_t actual) { return actual == towupper(input); }
// Produce only a valid wide character or WEOF from each tested byte.
static inline wint_t fixture_wide_input(int input) { return btowc(input); }
// Compare the selected Wove constant with the native typed end marker.
static inline bool fixture_weof(wint_t value) { return value == WEOF; }
/* Native scalar extension recipes use the shared private C/UTF-8 locale owner. */
#if defined(WOVE_TEST_WIDE_CLASSIFIERS)
#include "wide-query.h"
#endif
