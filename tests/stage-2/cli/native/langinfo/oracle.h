// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <langinfo.h>
#include <limits.h>
#include <locale.h>
#ifdef __APPLE__
#include <xlocale.h>
#endif
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <stdlib.h>
static pthread_mutex_t fixture_mutex = PTHREAD_MUTEX_INITIALIZER;
static inline bool fixture_begin(void) { return pthread_mutex_lock(&fixture_mutex) == 0 && setlocale(LC_ALL, "C") != NULL; }
static char *fixture_saved_currency;
static inline bool fixture_end(void) { free(fixture_saved_currency); fixture_saved_currency = NULL; return setlocale(LC_ALL,"C") != NULL && pthread_mutex_unlock(&fixture_mutex) == 0; }
static inline bool fixture_item(int32_t index, nl_item *result) {
 switch(index) {
#ifdef ABDAY_1
 case 0: *result=ABDAY_1; return true;
#endif
#ifdef ABDAY_2
 case 1: *result=ABDAY_2; return true;
#endif
#ifdef ABDAY_3
 case 2: *result=ABDAY_3; return true;
#endif
#ifdef ABDAY_4
 case 3: *result=ABDAY_4; return true;
#endif
#ifdef ABDAY_5
 case 4: *result=ABDAY_5; return true;
#endif
#ifdef ABDAY_6
 case 5: *result=ABDAY_6; return true;
#endif
#ifdef ABDAY_7
 case 6: *result=ABDAY_7; return true;
#endif
#ifdef ABMON_1
 case 7: *result=ABMON_1; return true;
#endif
#ifdef ABMON_10
 case 8: *result=ABMON_10; return true;
#endif
#ifdef ABMON_11
 case 9: *result=ABMON_11; return true;
#endif
#ifdef ABMON_12
 case 10: *result=ABMON_12; return true;
#endif
#ifdef ABMON_2
 case 11: *result=ABMON_2; return true;
#endif
#ifdef ABMON_3
 case 12: *result=ABMON_3; return true;
#endif
#ifdef ABMON_4
 case 13: *result=ABMON_4; return true;
#endif
#ifdef ABMON_5
 case 14: *result=ABMON_5; return true;
#endif
#ifdef ABMON_6
 case 15: *result=ABMON_6; return true;
#endif
#ifdef ABMON_7
 case 16: *result=ABMON_7; return true;
#endif
#ifdef ABMON_8
 case 17: *result=ABMON_8; return true;
#endif
#ifdef ABMON_9
 case 18: *result=ABMON_9; return true;
#endif
#ifdef ALTMON_1
 case 19: *result=ALTMON_1; return true;
#endif
#ifdef ALTMON_10
 case 20: *result=ALTMON_10; return true;
#endif
#ifdef ALTMON_11
 case 21: *result=ALTMON_11; return true;
#endif
#ifdef ALTMON_12
 case 22: *result=ALTMON_12; return true;
#endif
#ifdef ALTMON_2
 case 23: *result=ALTMON_2; return true;
#endif
#ifdef ALTMON_3
 case 24: *result=ALTMON_3; return true;
#endif
#ifdef ALTMON_4
 case 25: *result=ALTMON_4; return true;
#endif
#ifdef ALTMON_5
 case 26: *result=ALTMON_5; return true;
#endif
#ifdef ALTMON_6
 case 27: *result=ALTMON_6; return true;
#endif
#ifdef ALTMON_7
 case 28: *result=ALTMON_7; return true;
#endif
#ifdef ALTMON_8
 case 29: *result=ALTMON_8; return true;
#endif
#ifdef ALTMON_9
 case 30: *result=ALTMON_9; return true;
#endif
#ifdef ALT_DIGITS
 case 31: *result=ALT_DIGITS; return true;
#endif
#ifdef AM_STR
 case 32: *result=AM_STR; return true;
#endif
#ifdef CODESET
 case 33: *result=CODESET; return true;
#endif
#ifdef CRNCYSTR
 case 34: *result=CRNCYSTR; return true;
#endif
#ifdef CURRENCY_SYMBOL
 case 35: *result=CURRENCY_SYMBOL; return true;
#endif
#ifdef DAY_1
 case 36: *result=DAY_1; return true;
#endif
#ifdef DAY_2
 case 37: *result=DAY_2; return true;
#endif
#ifdef DAY_3
 case 38: *result=DAY_3; return true;
#endif
#ifdef DAY_4
 case 39: *result=DAY_4; return true;
#endif
#ifdef DAY_5
 case 40: *result=DAY_5; return true;
#endif
#ifdef DAY_6
 case 41: *result=DAY_6; return true;
#endif
#ifdef DAY_7
 case 42: *result=DAY_7; return true;
#endif
#ifdef DECIMAL_POINT
 case 43: *result=DECIMAL_POINT; return true;
#endif
#ifdef D_FMT
 case 44: *result=D_FMT; return true;
#endif
#ifdef D_MD_ORDER
 case 45: *result=D_MD_ORDER; return true;
#endif
#ifdef D_T_FMT
 case 46: *result=D_T_FMT; return true;
#endif
#ifdef ERA
 case 47: *result=ERA; return true;
#endif
#ifdef ERA_D_FMT
 case 48: *result=ERA_D_FMT; return true;
#endif
#ifdef ERA_D_T_FMT
 case 49: *result=ERA_D_T_FMT; return true;
#endif
#ifdef ERA_T_FMT
 case 50: *result=ERA_T_FMT; return true;
#endif
#ifdef ERA_YEAR
 case 51: *result=ERA_YEAR; return true;
#endif
#ifdef FRAC_DIGITS
 case 52: *result=FRAC_DIGITS; return true;
#endif
#ifdef GROUPING
 case 53: *result=GROUPING; return true;
#endif
#ifdef INT_CURR_SYMBOL
 case 54: *result=INT_CURR_SYMBOL; return true;
#endif
#ifdef INT_FRAC_DIGITS
 case 55: *result=INT_FRAC_DIGITS; return true;
#endif
#ifdef INT_N_CS_PRECEDES
 case 56: *result=INT_N_CS_PRECEDES; return true;
#endif
#ifdef INT_N_SEP_BY_SPACE
 case 57: *result=INT_N_SEP_BY_SPACE; return true;
#endif
#ifdef INT_N_SIGN_POSN
 case 58: *result=INT_N_SIGN_POSN; return true;
#endif
#ifdef INT_P_CS_PRECEDES
 case 59: *result=INT_P_CS_PRECEDES; return true;
#endif
#ifdef INT_P_SEP_BY_SPACE
 case 60: *result=INT_P_SEP_BY_SPACE; return true;
#endif
#ifdef INT_P_SIGN_POSN
 case 61: *result=INT_P_SIGN_POSN; return true;
#endif
#ifdef MON_1
 case 62: *result=MON_1; return true;
#endif
#ifdef MON_10
 case 63: *result=MON_10; return true;
#endif
#ifdef MON_11
 case 64: *result=MON_11; return true;
#endif
#ifdef MON_12
 case 65: *result=MON_12; return true;
#endif
#ifdef MON_2
 case 66: *result=MON_2; return true;
#endif
#ifdef MON_3
 case 67: *result=MON_3; return true;
#endif
#ifdef MON_4
 case 68: *result=MON_4; return true;
#endif
#ifdef MON_5
 case 69: *result=MON_5; return true;
#endif
#ifdef MON_6
 case 70: *result=MON_6; return true;
#endif
#ifdef MON_7
 case 71: *result=MON_7; return true;
#endif
#ifdef MON_8
 case 72: *result=MON_8; return true;
#endif
#ifdef MON_9
 case 73: *result=MON_9; return true;
#endif
#ifdef MON_DECIMAL_POINT
 case 74: *result=MON_DECIMAL_POINT; return true;
#endif
#ifdef MON_GROUPING
 case 75: *result=MON_GROUPING; return true;
#endif
#ifdef MON_THOUSANDS_SEP
 case 76: *result=MON_THOUSANDS_SEP; return true;
#endif
#ifdef NEGATIVE_SIGN
 case 77: *result=NEGATIVE_SIGN; return true;
#endif
#ifdef NOEXPR
 case 78: *result=NOEXPR; return true;
#endif
#ifdef NOSTR
 case 79: *result=NOSTR; return true;
#endif
#ifdef N_CS_PRECEDES
 case 80: *result=N_CS_PRECEDES; return true;
#endif
#ifdef N_SEP_BY_SPACE
 case 81: *result=N_SEP_BY_SPACE; return true;
#endif
#ifdef N_SIGN_POSN
 case 82: *result=N_SIGN_POSN; return true;
#endif
#ifdef PM_STR
 case 83: *result=PM_STR; return true;
#endif
#ifdef POSITIVE_SIGN
 case 84: *result=POSITIVE_SIGN; return true;
#endif
#ifdef P_CS_PRECEDES
 case 85: *result=P_CS_PRECEDES; return true;
#endif
#ifdef P_SEP_BY_SPACE
 case 86: *result=P_SEP_BY_SPACE; return true;
#endif
#ifdef P_SIGN_POSN
 case 87: *result=P_SIGN_POSN; return true;
#endif
#ifdef RADIXCHAR
 case 88: *result=RADIXCHAR; return true;
#endif
#ifdef THOUSANDS_SEP
 case 89: *result=THOUSANDS_SEP; return true;
#endif
#ifdef THOUSEP
 case 90: *result=THOUSEP; return true;
#endif
#ifdef T_FMT
 case 91: *result=T_FMT; return true;
#endif
#ifdef T_FMT_AMPM
 case 92: *result=T_FMT_AMPM; return true;
#endif
#ifdef YESEXPR
 case 93: *result=YESEXPR; return true;
#endif
#ifdef YESSTR
 case 94: *result=YESSTR; return true;
#endif
 default: return false;
 }
}
static inline bool fixture_constant(int32_t index, nl_item actual) {
 nl_item expected;
 return fixture_item(index,&expected) && actual == expected;
}
static inline bool fixture_text(int32_t index, const char *actual) {
 nl_item item;
 return fixture_item(index,&item) && strcmp(actual,nl_langinfo(item)) == 0;
}
static inline bool fixture_byte(int32_t index, char actual) {
 nl_item item;
 return fixture_item(index,&item) && actual == *nl_langinfo(item);
}
#if defined(__APPLE__) || defined(LC_CTYPE_MASK)
static inline locale_t fixture_c_locale(void) { return newlocale(LC_ALL_MASK,"C",(locale_t)0); }
static inline bool fixture_locale_text(int32_t index, locale_t locale, const char *actual) {
 nl_item item;
 return fixture_item(index,&item) && strcmp(actual,nl_langinfo_l(item,locale)) == 0;
}
static inline bool fixture_locale_byte(int32_t index, locale_t locale, char actual) {
 nl_item item;
 return fixture_item(index,&item) && actual == *nl_langinfo_l(item,locale);
}
#endif
#ifdef NL_LOCALE_NAME
static inline int32_t fixture_category(void) { return LC_CTYPE; }
static inline bool fixture_locale_name(nl_item actual) { return actual == NL_LOCALE_NAME(LC_CTYPE); }
#endif

#if defined(__APPLE__) || defined(LC_CTYPE_MASK)
static const char *const fixture_currency_names[] = {"en_US.UTF-8","en_US.utf8","de_DE.UTF-8","de_DE.utf8","fr_FR.UTF-8","en_GB.UTF-8"};
static inline bool fixture_save_currency(const char *value) {
 if (!value || !*value) return false;
 char *copy = malloc(strlen(value)+1);
 if (!copy) return false;
 strcpy(copy,value);
 free(fixture_saved_currency);
 fixture_saved_currency=copy;
 return true;
}
static inline bool fixture_global_currency_first(void) {
 for (size_t i=0;i<sizeof fixture_currency_names/sizeof *fixture_currency_names;++i)
  if (setlocale(LC_MONETARY,fixture_currency_names[i]) && fixture_save_currency(nl_langinfo(CRNCYSTR))) return true;
 return false;
}
static inline bool fixture_global_currency_other(void) {
 for (size_t i=0;i<sizeof fixture_currency_names/sizeof *fixture_currency_names;++i) {
  if (!setlocale(LC_MONETARY,fixture_currency_names[i])) continue;
  const char *value=nl_langinfo(CRNCYSTR);
  if (value && *value && strcmp(value,fixture_saved_currency)) return true;
 }
 return false;
}
static inline locale_t fixture_local_currency_first(void) {
 for (size_t i=0;i<sizeof fixture_currency_names/sizeof *fixture_currency_names;++i) {
  locale_t locale=newlocale(LC_ALL_MASK,fixture_currency_names[i],(locale_t)0);
  if (!locale) continue;
  if (fixture_save_currency(nl_langinfo_l(CRNCYSTR,locale))) return locale;
  freelocale(locale);
 }
 return (locale_t)0;
}
static inline locale_t fixture_local_currency_other(void) {
 for (size_t i=0;i<sizeof fixture_currency_names/sizeof *fixture_currency_names;++i) {
  locale_t locale=newlocale(LC_ALL_MASK,fixture_currency_names[i],(locale_t)0);
  if (!locale) continue;
  const char *value=nl_langinfo_l(CRNCYSTR,locale);
  if (value && *value && strcmp(value,fixture_saved_currency)) return locale;
  freelocale(locale);
 }
 return (locale_t)0;
}
static inline bool fixture_currency_matches(const char *value) { return fixture_saved_currency && strcmp(value,fixture_saved_currency)==0; }
static inline bool fixture_require_currency(void) {
#ifdef __APPLE__
 return true;
#else
 return false;
#endif
}
#endif

/* Stop at the public semantic marker before considering any later native byte. */
static inline bool fixture_grouping_matches(const char *native, const uint8_t *actual, size_t count) {
 if (native == NULL) return false;
 for (size_t i = 0; i < count; ++i) {
  unsigned char byte = (unsigned char)native[i];
  if (actual[i] != byte) return false;
  if (byte == 0 || byte == CHAR_MAX) return i + 1 == count;
 }
 return false;
}
static inline bool fixture_grouping(int32_t index, const uint8_t *actual, size_t count) {
 nl_item item;
 return fixture_item(index,&item) && fixture_grouping_matches(nl_langinfo(item),actual,count);
}
#if defined(__APPLE__) || defined(LC_CTYPE_MASK)
static inline bool fixture_locale_grouping(int32_t index, locale_t locale, const uint8_t *actual, size_t count) {
 nl_item item;
 return fixture_item(index,&item) && fixture_grouping_matches(nl_langinfo_l(item,locale),actual,count);
}
static inline locale_t fixture_grouping_locale(void) {
 const char *names[] = {"en_US.UTF-8", "en_US.utf8", "hi_IN.UTF-8", "C"};
 for (size_t i = 0; i < sizeof names / sizeof names[0]; ++i) {
  locale_t locale = newlocale(LC_ALL_MASK,names[i],(locale_t)0);
  if (locale != (locale_t)0) return locale;
 }
 return (locale_t)0;
}
#endif
