/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_TEST_WIDE_QUERY_H
#define WOVE_TEST_WIDE_QUERY_H
#include <errno.h>
#include <locale.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>
#if defined(__APPLE__)
#include <xlocale.h>
#endif

enum { wide_query_values = 13, wide_query_cases = 5, wide_query_extent = 4 };
static const wchar_t wide_query_data[] = {
 L'\0', L' ', L'A', L'z', L'9', L'\t', L'\n',
 L'\u00e9', L'\u0301', L'\u4e00', L'\u3042', L'\u20ac'
};
typedef struct fixture_wide_query {
 locale_t original, owned;
 char global_name[128];
 int original_errno, seed;
 bool active, utf8;
 bool scalar[2][wide_query_values];
 bool counted[2][wide_query_cases][wide_query_extent + 1];
 bool classified[2][wide_query_values][7];
} fixture_wide_query;
static int wide_query_live, wide_query_drops, wide_query_restores;
static int wide_query_allocations, wide_query_releases;

/* Restore the prior thread locale, verify global stability and release only the owned locale. */
static inline void wide_query_drop(fixture_wide_query *context)
{
 bool restored = true;
 if (context->active) {
  restored = uselocale(context->original) != (locale_t)0
   && uselocale((locale_t)0) == context->original;
 }
 if (context->owned != (locale_t)0) {
  freelocale(context->owned);
  wide_query_releases++;
 }
 const char *name = setlocale(LC_CTYPE, NULL);
 if (context->global_name[0] != '\0') {
  restored = restored && name != NULL && strcmp(name, context->global_name) == 0;
 }
 int saved_errno = context->original_errno;
 wide_query_drops++;
 wide_query_restores += restored;
 wide_query_live--;
 free(context);
 errno = saved_errno;
}

/* Own a private C or UTF-8 LC_CTYPE locale; fail before and after activation on demand. */
static inline fixture_wide_query *wide_query_new(int utf8, int fail)
{
 int saved_errno = errno;
 fixture_wide_query *context = calloc(1, sizeof(*context));
 if (context == NULL) { errno = saved_errno; return NULL; }
 wide_query_live++;
 context->original_errno = saved_errno;
 context->utf8 = utf8 != 0;
 context->original = uselocale((locale_t)0);
 const char *global = setlocale(LC_CTYPE, NULL);
 if (context->original == (locale_t)0 || global == NULL || strlen(global) >= sizeof(context->global_name)) {
  wide_query_drop(context); return NULL;
 }
 memcpy(context->global_name, global, strlen(global) + 1);
#if defined(__APPLE__)
 const char *name = context->utf8 ? "en_US.UTF-8" : "C";
#else
 const char *name = context->utf8 ? "C.UTF-8" : "C";
#endif
 context->owned = newlocale(LC_CTYPE_MASK, name, (locale_t)0);
 if (context->owned == (locale_t)0) { wide_query_drop(context); return NULL; }
 wide_query_allocations++;
 /* The first failure owns storage without changing the caller's locale binding. */
 if (fail == 1) { wide_query_drop(context); return NULL; }
 if (uselocale(context->owned) == (locale_t)0) { wide_query_drop(context); return NULL; }
 context->active = true;
 /* The second failure must restore an already active private locale. */
 if (fail == 2) { wide_query_drop(context); return NULL; }
 errno = saved_errno;
 return context;
}

/* Keep non-ASCII samples inside the UTF-8 context and add WEOF only for classifiers. */
static inline int wide_query_samples(const fixture_wide_query *context)
{
 int count = context->utf8 ? 12 : 7;
#if defined(WOVE_TEST_WIDE_CLASSIFIERS)
 count++;
#endif
 return count;
}

/* Return the exact native wchar_t object instead of substituting an integer carrier. */
static inline wchar_t wide_query_wchar(int index) { return wide_query_data[index]; }

/* Preserve the native WEOF type and valid locale-specific classification input domain. */
static inline wint_t wide_query_wint(const fixture_wide_query *context, int index)
{
 return index == wide_query_samples(context) - 1 ? WEOF : (wint_t)wide_query_data[index];
}

/* Reset only errno so each actual/reference pair starts in the same private locale and status. */
static inline bool wide_query_prepare(fixture_wide_query *context, int seed)
{
 if (seed < 0 || seed > 1 || uselocale((locale_t)0) != context->owned) { return false; }
 context->seed = seed;
 errno = seed == 0 ? EDOM : ERANGE;
 return true;
}

#if defined(WOVE_TEST_WIDE_WIDTH)
static int (*volatile wide_query_one)(wchar_t) = wcwidth;
static int (*volatile wide_query_many)(const wchar_t *, size_t) = wcswidth;

/* Counted cases include full unterminated input, NUL stops and nonprinting failure. */
static inline int wide_query_case_count(const fixture_wide_query *context)
{
 return context->utf8 ? 5 : 4;
}

/* Supply independent native corpus elements; Wove builds its own initialized array from them. */
static inline wchar_t wide_query_element(int which, int index)
{
 static const wchar_t values[wide_query_cases][wide_query_extent] = {
  { L'A', L'B', L'C', L'D' }, { L'A', L'\0', L'B', L'C' },
  { L'A', L'\n', L'B', L'\0' }, { L'\0', L'A', L'B', L'C' },
  { L'\u00e9', L'\u0301', L'\u4e00', L'\0' }
 };
 return values[which][index];
}

/* Compare an actual scalar call with an independently produced native argument and reference. */
static inline bool wide_query_observe_one(fixture_wide_query *context, int index, int actual, int actual_errno)
{
 int seed = context->seed;
 if (index < 0 || index >= wide_query_samples(context) || context->scalar[seed][index]) { return false; }
 if (!wide_query_prepare(context, seed)) { return false; }
 int expected = wide_query_one(wide_query_data[index]);
 int expected_errno = errno;
 if (actual != expected || actual_errno != expected_errno) { return false; }
 context->scalar[seed][index] = true;
 return true;
}

/* Reconstruct reference input separately and ensure the actual read-only view is unchanged. */
static inline bool wide_query_observe_many(fixture_wide_query *context, int which, size_t count,
 const wchar_t *input, size_t length, int actual, int actual_errno)
{
 int seed = context->seed;
 if (which < 0 || which >= wide_query_case_count(context) || count > wide_query_extent
  || length != wide_query_extent || context->counted[seed][which][count]) { return false; }
 wchar_t expected_input[wide_query_extent];
 for (int index = 0; index < wide_query_extent; index++) {
  expected_input[index] = wide_query_element(which, index);
  if (input[index] != expected_input[index]) { return false; }
 }
 if (!wide_query_prepare(context, seed)) { return false; }
 int expected = wide_query_many(expected_input, count);
 int expected_errno = errno;
 if (actual != expected || actual_errno != expected_errno) { return false; }
 context->counted[seed][which][count] = true;
 return true;
}
#endif

#if defined(WOVE_TEST_WIDE_CLASSIFIERS)
static int (*volatile wide_query_classifiers[])(wint_t) = {
 iswascii, iswhexnumber, iswideogram, iswnumber, iswphonogram, iswrune, iswspecial
};

/* Keep each Darwin predicate's exact integer mask and errno against an independent native call. */
static inline bool wide_query_observe_class(fixture_wide_query *context, int operation, int index,
 int actual, int actual_errno)
{
 int seed = context->seed;
 if (operation < 0 || operation >= 7 || index < 0 || index >= wide_query_samples(context)
  || context->classified[seed][index][operation]) { return false; }
 if (!wide_query_prepare(context, seed)) { return false; }
 int expected = wide_query_classifiers[operation](wide_query_wint(context, index));
 int expected_errno = errno;
 if (actual != expected || actual_errno != expected_errno) { return false; }
 context->classified[seed][index][operation] = true;
 return true;
}
#endif

/* Require all admitted locale/seed cases, or exactly the first complete sample on early return. */
static inline bool wide_query_complete(const fixture_wide_query *context, bool early)
{
 for (int seed = 0; seed < 2; seed++) {
  for (int index = 0; index < wide_query_values; index++) {
   bool expected = early ? seed == 0 && index == 0 : index < wide_query_samples(context);
#if defined(WOVE_TEST_WIDE_WIDTH)
   if (context->scalar[seed][index] != expected) { return false; }
#else
   for (int operation = 0; operation < 7; operation++) {
    if (context->classified[seed][index][operation] != expected) { return false; }
   }
#endif
  }
#if defined(WOVE_TEST_WIDE_WIDTH)
  for (int which = 0; which < wide_query_cases; which++) {
   for (int count = 0; count <= wide_query_extent; count++) {
    bool expected = !early && which < wide_query_case_count(context);
    if (context->counted[seed][which][count] != expected) { return false; }
   }
  }
#endif
 }
 return true;
}

/* Every partial, normal and early owner drop must restore the caller and free one private locale. */
static inline bool wide_query_clean(int drops)
{
 return wide_query_live == 0 && wide_query_drops == drops && wide_query_restores == drops
  && wide_query_allocations == wide_query_releases;
}
#endif
