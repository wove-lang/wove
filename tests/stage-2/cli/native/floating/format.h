/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_TEST_FLOATING_FORMAT_H
#define WOVE_TEST_FLOATING_FORMAT_H
#include <errno.h>
#include <fenv.h>
#include <float.h>
#include <locale.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(WOVE_TEST_STDLIB_FORMAT_NATIVE)
#include "float64x.h"
#include "float128.h"
enum { fixture_format_widths = 5 };
typedef _Float32 fixture_format_float32;
typedef _Float64 fixture_format_float64;
#else
enum { fixture_format_widths = 3 };
typedef float fixture_format_float32;
typedef double fixture_format_float64;
#endif

enum { fixture_format_count = 16, fixture_format_capacities = 6,
 fixture_format_storage = 128, fixture_format_start = 5, fixture_format_extent = 96 };
static const char *const fixture_format_patterns[] = {
 "%g", "%G", "%.3f", "%A", "%.9g", "%a", "%.17e", "%.21E",
 "%.6g", "%F", "%G", "%.1f", "%.1f", "%.2f", "%.2f", "%.g"
};
static const int fixture_format_modes[] = { FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO };
/* Volatile native call targets keep references independent under optimized compilation. */
#if defined(WOVE_TEST_STDLIB_FORMAT_NATIVE)
static int (*volatile format_ref32)(char *, size_t, const char *, _Float32) = strfromf32;
static int (*volatile format_ref64)(char *, size_t, const char *, _Float64) = strfromf64;
static int (*volatile format_ref32x)(char *, size_t, const char *, _Float32x) = strfromf32x;
static int (*volatile format_ref64x)(char *, size_t, const char *, _Float64x) = strfromf64x;
static int (*volatile format_ref128)(char *, size_t, const char *, _Float128) = strfromf128;
#else
static int (*volatile format_ref32)(char *, size_t, const char *, float) = strfromf;
static int (*volatile format_ref64)(char *, size_t, const char *, double) = strfromd;
static int (*volatile format_ref_long)(char *, size_t, const char *, long double) = strfroml;
#endif
typedef struct fixture_format_context {
 fenv_t original_env, quiet_env;
#if defined(WOVE_TEST_STDLIB_FORMAT_LOCALE)
 locale_t original_locale, private_locale;
 int original_traps;
 bool locale_active;
#endif
 char locale_name[256];
 int original_errno, original_round, original_flags;
 int mode, seeded;
 bool env_saved;
 bool seen[fixture_format_widths][4][2][fixture_format_count][fixture_format_capacities];
} fixture_format_context;
static int fixture_format_live, fixture_format_drops, fixture_format_restores;

/* Restore owned fenv/errno and verify the caller locale on partial, normal and early exits. */
static inline void format_drop(fixture_format_context *context)
{
 bool restored = true;
#if defined(WOVE_TEST_STDLIB_FORMAT_LOCALE)
 /* GNU profiles independently verify restoration of the private thread-locale loan. */
 if (context->locale_active) {
  restored = uselocale(context->original_locale) != (locale_t)0
   && uselocale((locale_t)0) == context->original_locale;
 }
 if (context->private_locale != (locale_t)0) { freelocale(context->private_locale); }
#endif
 /* Every profile observes its actual global numeric locale without changing it. */
 const char *locale_name = setlocale(LC_NUMERIC, NULL);
 if (context->locale_name[0] != '\0') {
  restored = locale_name != NULL && strcmp(locale_name, context->locale_name) == 0 && restored;
 }
 if (context->env_saved) {
  restored = fesetenv(&context->original_env) == 0 && restored;
  restored = restored && fegetround() == context->original_round
   && fetestexcept(FE_ALL_EXCEPT) == context->original_flags;
#if defined(WOVE_TEST_STDLIB_FORMAT_LOCALE)
  restored = restored && fegetexcept() == context->original_traps;
#endif
 }
 int saved_errno = context->original_errno;
 fixture_format_drops++;
 fixture_format_restores += restored;
 fixture_format_live--;
 free(context);
 errno = saved_errno;
}

/* Hold the full native fenv in every profile and own a private thread locale where exposed. */
static inline fixture_format_context *format_new(int fail)
{
 int saved_errno = errno;
 fixture_format_context *context = calloc(1, sizeof(*context));
 if (context == NULL) { errno = saved_errno; return NULL; }
 fixture_format_live++;
 context->original_errno = saved_errno;
 context->original_round = fegetround();
 context->original_flags = fetestexcept(FE_ALL_EXCEPT);
#if defined(WOVE_TEST_STDLIB_FORMAT_LOCALE)
 context->original_traps = fegetexcept();
 context->original_locale = uselocale((locale_t)0);
#endif
 const char *locale_name = setlocale(LC_NUMERIC, NULL);
 /* The bounded test snapshot refuses an unexpected locale name rather than truncating it. */
 if (locale_name == NULL || strlen(locale_name) >= sizeof(context->locale_name)) {
  format_drop(context); return NULL;
 }
 memcpy(context->locale_name, locale_name, strlen(locale_name) + 1);
 if (feholdexcept(&context->original_env) != 0) { format_drop(context); return NULL; }
 context->env_saved = true;
 /* The first forced failure owns only its floating environment. */
 if (fail == 1) { format_drop(context); return NULL; }
#if defined(WOVE_TEST_STDLIB_FORMAT_LOCALE)
 context->private_locale = newlocale(LC_NUMERIC_MASK | LC_CTYPE_MASK, "C", (locale_t)0);
 if (context->private_locale == (locale_t)0 || uselocale(context->private_locale) == (locale_t)0) {
  format_drop(context); return NULL;
 }
 context->locale_active = true;
#endif
 /* GNU's second forced failure also owns an activated private thread locale. */
 if (fegetenv(&context->quiet_env) != 0 || fail == 2) { format_drop(context); return NULL; }
 errno = saved_errno;
 return context;
}

/* Produce real native float values, including precision, range and rounding boundaries. */
static inline fixture_format_float32 format_value32(int index)
{
 static const fixture_format_float32 values[] = { 0.0f, -0.0f, 1.25f, -1.25f, 1.0f/3.0f, 0x1.000002p0f, FLT_TRUE_MIN, FLT_MIN, FLT_MAX, INFINITY, NAN, 1.25f, -1.25f, 0.125f, 1.005f, 1.25f };
 return values[index];
}

/* Produce real native double values, including precision, range and rounding boundaries. */
static inline fixture_format_float64 format_value64(int index)
{
 static const fixture_format_float64 values[] = { 0.0, -0.0, 1.25, -1.25, 1.0/3.0, 0x1.0000000000001p0, DBL_TRUE_MIN, DBL_MIN, DBL_MAX, INFINITY, NAN, 1.25, -1.25, 0.125, 1.005, 1.25 };
 return values[index];
}

#if defined(WOVE_TEST_STDLIB_FORMAT_NATIVE)
/* Produce exact native Float32x values in its recorded binary64 format. */
static inline _Float32x format_value32x(int index)
{
 static const _Float32x values[] = { 0.0, -0.0, 1.25, -1.25, 1.0/3.0, 0x1.0000000000001p0, DBL_TRUE_MIN, DBL_MIN, DBL_MAX, INFINITY, NAN, 1.25, -1.25, 0.125, 1.005, 1.25 };
 return values[index];
}

/* Map range-sensitive format cases to the existing native representation corpus. */
static inline int format_wide_seed(int index)
{
 static const int seeds[] = { 0, 1, -1, -1, -1, 18, 2, 10, 22, 24, 26, -1, -1, -1, -1, -1 };
 return seeds[index];
}

/* Produce native Float64x range/precision boundaries without a builtin intermediary. */
static inline _Float64x format_value64x(int index)
{
 static const _Float64x values[] = { 0, 0, (_Float64x)5/4, -(_Float64x)5/4, (_Float64x)1/3, 0, 0, 0, 0, 0, 0, (_Float64x)5/4, -(_Float64x)5/4, (_Float64x)1/8, (_Float64x)1005/1000, (_Float64x)5/4 };
 int seed = format_wide_seed(index);
 if (seed < 0) { return values[index]; }
 _Float64x value;
 /* Unsupported native storage is a real test failure, never an unavailable-case skip. */
 if (!fixture_f64x_seed(&value, seed)) { abort(); }
 return value;
}

/* Produce all native Float128 semantic bits through the existing binary128 corpus. */
static inline _Float128 format_value128(int index)
{
 static const _Float128 values[] = { 0, 0, (_Float128)5/4, -(_Float128)5/4, (_Float128)1/3, 0, 0, 0, 0, 0, 0, (_Float128)5/4, -(_Float128)5/4, (_Float128)1/8, (_Float128)1005/1000, (_Float128)5/4 };
 int seed = format_wide_seed(index);
 if (seed < 0) { return values[index]; }
 _Float128 value;
 /* This helper constructs the actual native object, including its quiet NaN encoding. */
 if (!fixture_f128_seed(&value, seed)) { abort(); }
 return value;
}
#else
/* Produce real native long double values, including precision, range and rounding boundaries. */
static inline long double format_valuelong(int index)
{
 static const long double values[] = { 0.0L, -0.0L, 1.25L, -1.25L, 1.0L/3.0L, 1.0L + LDBL_EPSILON, LDBL_TRUE_MIN, LDBL_MIN, LDBL_MAX, INFINITY, NAN, 1.25L, -1.25L, 0.125L, 1.005L, 1.25L };
 return values[index];
}
#endif

/* Snapshot an ordinary valid native format; no test or product format parser is involved. */
static inline const char *format_text(int index)
{
 return fixture_format_patterns[index];
}

/* Restore a quiet environment, then seed identical rounding, sticky flags and errno. */
static inline bool format_prepare(fixture_format_context *context, int mode, int seeded)
{
 context->mode = mode;
 context->seeded = seeded;
 /* The bounded Wove loops select every native mode and both sticky-flag states. */
 if (mode < 0 || mode >= 4 || seeded < 0 || seeded >= 2
  || fesetenv(&context->quiet_env) != 0 || fesetround(fixture_format_modes[mode]) != 0) { return false; }
 if (seeded != 0 && feraiseexcept(FE_DIVBYZERO | FE_INEXACT) != 0) { return false; }
 errno = E2BIG;
 return true;
}

/* Obtain exact required lengths through the actual native operation with the actual input type. */
static inline int format_reference(int width, int index, char *output, size_t capacity)
{
 if (width == 0) { return format_ref32(output, capacity, fixture_format_patterns[index], format_value32(index)); }
 if (width == 1) { return format_ref64(output, capacity, fixture_format_patterns[index], format_value64(index)); }
#if defined(WOVE_TEST_STDLIB_FORMAT_NATIVE)
 if (width == 2) { return format_ref32x(output, capacity, fixture_format_patterns[index], format_value32x(index)); }
 if (width == 3) { return format_ref64x(output, capacity, fixture_format_patterns[index], format_value64x(index)); }
 return format_ref128(output, capacity, fixture_format_patterns[index], format_value128(index));
#else
 return format_ref_long(output, capacity, fixture_format_patterns[index], format_valuelong(index));
#endif
}

/* Cover zero/one/two capacities, exact fit, full fit and a larger bounded caller buffer. */
static inline size_t format_capacity(int width, int index, int capacity_index)
{
 if (capacity_index < 3) { return (size_t)capacity_index; }
 if (capacity_index == 5) { return fixture_format_extent; }
 int needed = format_reference(width, index, NULL, 0);
 /* The finite-precision valid corpus fits the declared bounded output extent. */
 if (needed < 0 || needed >= fixture_format_extent) { return SIZE_MAX; }
 return (size_t)needed + (capacity_index == 4 ? 1u : 0u);
}

/* Capture effects immediately after the Wove call, before any reference call or comparison. */
static inline int format_flags(void) { return fetestexcept(FE_ALL_EXCEPT); }
/* Reading the selected rounding mode leaves the actual result observation intact. */
static inline int format_round(void) { return fegetround(); }

/* Check the native buffer contract independently of the reference formatter's storage writes. */
static inline bool format_bounds(const unsigned char *storage, size_t capacity, int count)
{
 if (capacity > fixture_format_extent) { return false; }
 /* Zero capacity preserves the entire arena; other calls may write only their bounded prefix. */
 for (size_t byte = 0; byte < fixture_format_storage; byte++) {
  bool writable = byte >= fixture_format_start && byte < fixture_format_start + capacity;
  if (!writable && storage[byte] != 0xa5) { return false; }
 }
 /* The terminator belongs inside capacity and is excluded from a nonnegative returned count. */
 if (capacity != 0 && count >= 0) {
  size_t end = (size_t)count < capacity ? (size_t)count : capacity - 1;
  if (storage[fixture_format_start + end] != 0) { return false; }
 }
 return true;
}

/* Replay the same native operation and compare full guarded storage, count and errno/fenv state. */
static inline bool format_observe(fixture_format_context *context, int width, int index, int capacity_index,
 const unsigned char *actual, size_t length, int count, int actual_errno, int flags, int rounding)
{
 int mode = context->mode, seeded = context->seeded;
 if (width < 0 || width >= fixture_format_widths || index < 0 || index >= fixture_format_count
  || capacity_index < 0 || capacity_index >= fixture_format_capacities
  || length != fixture_format_storage || context->seen[width][mode][seeded][index][capacity_index]) { return false; }
 unsigned char expected[fixture_format_storage];
 memset(expected, 0xa5, sizeof(expected));
 if (!format_prepare(context, mode, seeded)) { return false; }
 size_t capacity = format_capacity(width, index, capacity_index);
 if (!format_prepare(context, mode, seeded)) { return false; }
 int expected_count = format_reference(width, index, (char *)expected + fixture_format_start, capacity);
 int expected_errno = errno;
 int expected_flags = fetestexcept(FE_ALL_EXCEPT);
 int expected_round = fegetround();
 bool valid = count == expected_count && actual_errno == expected_errno
  && flags == expected_flags && rounding == expected_round
  && memcmp(actual, expected, sizeof(expected)) == 0
  && format_bounds(actual, capacity, count) && format_bounds(expected, capacity, expected_count);
 /* Never treat a negative native count or a truncated buffer as a complete C string. */
 if (!valid) {
  fprintf(stderr, "strfrom width=%d case=%d capacity=%zu mode=%d seeded=%d count=%d/%d errno=%d/%d flags=%d/%d round=%d/%d\n",
   width, index, capacity, mode, seeded, count, expected_count, actual_errno, expected_errno,
   flags, expected_flags, rounding, expected_round);
  return false;
 }
 context->seen[width][mode][seeded][index][capacity_index] = true;
 return true;
}

/* Require the complete matrix, or exactly the first call of each type on an early owner exit. */
static inline bool format_complete(const fixture_format_context *context, bool early)
{
 for (int width = 0; width < fixture_format_widths; width++) {
  for (int mode = 0; mode < 4; mode++) {
   for (int seeded = 0; seeded < 2; seeded++) {
    for (int index = 0; index < fixture_format_count; index++) {
     for (int capacity = 0; capacity < fixture_format_capacities; capacity++) {
      bool expected = !early || (mode == 0 && seeded == 0 && index == 0 && capacity == 0);
      if (context->seen[width][mode][seeded][index][capacity] != expected) { return false; }
     }
    }
   }
  }
 }
 return true;
}

/* Check environment-only failure, locale-active failure, normal and early cleanup independently. */
static inline bool format_clean(int drops)
{
 return fixture_format_live == 0 && fixture_format_drops == drops && fixture_format_restores == drops;
}
#endif
