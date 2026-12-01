// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdbit.h>
#include <stdint.h>
#include <stddef.h>

// Supply the highest native power of two without assuming an integer width.
static inline unsigned char fixture_UChar(void) { return (unsigned char)((unsigned char)~(unsigned char)0 / 2 + 1); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_leading_zeros_uc(unsigned char value, unsigned int actual) { return actual == stdc_leading_zeros_uc(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_leading_ones_uc(unsigned char value, unsigned int actual) { return actual == stdc_leading_ones_uc(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_trailing_zeros_uc(unsigned char value, unsigned int actual) { return actual == stdc_trailing_zeros_uc(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_trailing_ones_uc(unsigned char value, unsigned int actual) { return actual == stdc_trailing_ones_uc(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_leading_zero_uc(unsigned char value, unsigned int actual) { return actual == stdc_first_leading_zero_uc(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_leading_one_uc(unsigned char value, unsigned int actual) { return actual == stdc_first_leading_one_uc(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_trailing_zero_uc(unsigned char value, unsigned int actual) { return actual == stdc_first_trailing_zero_uc(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_trailing_one_uc(unsigned char value, unsigned int actual) { return actual == stdc_first_trailing_one_uc(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_count_zeros_uc(unsigned char value, unsigned int actual) { return actual == stdc_count_zeros_uc(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_count_ones_uc(unsigned char value, unsigned int actual) { return actual == stdc_count_ones_uc(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_has_single_bit_uc(unsigned char value, _Bool actual) { return actual == stdc_has_single_bit_uc(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_bit_width_uc(unsigned char value, unsigned int actual) { return actual == stdc_bit_width_uc(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_bit_floor_uc(unsigned char value, unsigned char actual) { return actual == stdc_bit_floor_uc(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_bit_ceil_uc(unsigned char value, unsigned char actual) { return actual == stdc_bit_ceil_uc(value); }

// Supply the highest native power of two without assuming an integer width.
static inline unsigned short fixture_UShort(void) { return (unsigned short)((unsigned short)~(unsigned short)0 / 2 + 1); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_leading_zeros_us(unsigned short value, unsigned int actual) { return actual == stdc_leading_zeros_us(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_leading_ones_us(unsigned short value, unsigned int actual) { return actual == stdc_leading_ones_us(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_trailing_zeros_us(unsigned short value, unsigned int actual) { return actual == stdc_trailing_zeros_us(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_trailing_ones_us(unsigned short value, unsigned int actual) { return actual == stdc_trailing_ones_us(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_leading_zero_us(unsigned short value, unsigned int actual) { return actual == stdc_first_leading_zero_us(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_leading_one_us(unsigned short value, unsigned int actual) { return actual == stdc_first_leading_one_us(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_trailing_zero_us(unsigned short value, unsigned int actual) { return actual == stdc_first_trailing_zero_us(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_trailing_one_us(unsigned short value, unsigned int actual) { return actual == stdc_first_trailing_one_us(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_count_zeros_us(unsigned short value, unsigned int actual) { return actual == stdc_count_zeros_us(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_count_ones_us(unsigned short value, unsigned int actual) { return actual == stdc_count_ones_us(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_has_single_bit_us(unsigned short value, _Bool actual) { return actual == stdc_has_single_bit_us(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_bit_width_us(unsigned short value, unsigned int actual) { return actual == stdc_bit_width_us(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_bit_floor_us(unsigned short value, unsigned short actual) { return actual == stdc_bit_floor_us(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_bit_ceil_us(unsigned short value, unsigned short actual) { return actual == stdc_bit_ceil_us(value); }

// Supply the highest native power of two without assuming an integer width.
static inline unsigned int fixture_UInt(void) { return (unsigned int)((unsigned int)~(unsigned int)0 / 2 + 1); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_leading_zeros_ui(unsigned int value, unsigned int actual) { return actual == stdc_leading_zeros_ui(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_leading_ones_ui(unsigned int value, unsigned int actual) { return actual == stdc_leading_ones_ui(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_trailing_zeros_ui(unsigned int value, unsigned int actual) { return actual == stdc_trailing_zeros_ui(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_trailing_ones_ui(unsigned int value, unsigned int actual) { return actual == stdc_trailing_ones_ui(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_leading_zero_ui(unsigned int value, unsigned int actual) { return actual == stdc_first_leading_zero_ui(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_leading_one_ui(unsigned int value, unsigned int actual) { return actual == stdc_first_leading_one_ui(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_trailing_zero_ui(unsigned int value, unsigned int actual) { return actual == stdc_first_trailing_zero_ui(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_trailing_one_ui(unsigned int value, unsigned int actual) { return actual == stdc_first_trailing_one_ui(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_count_zeros_ui(unsigned int value, unsigned int actual) { return actual == stdc_count_zeros_ui(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_count_ones_ui(unsigned int value, unsigned int actual) { return actual == stdc_count_ones_ui(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_has_single_bit_ui(unsigned int value, _Bool actual) { return actual == stdc_has_single_bit_ui(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_bit_width_ui(unsigned int value, unsigned int actual) { return actual == stdc_bit_width_ui(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_bit_floor_ui(unsigned int value, unsigned int actual) { return actual == stdc_bit_floor_ui(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_bit_ceil_ui(unsigned int value, unsigned int actual) { return actual == stdc_bit_ceil_ui(value); }

// Supply the highest native power of two without assuming an integer width.
static inline unsigned long fixture_ULong(void) { return (unsigned long)((unsigned long)~(unsigned long)0 / 2 + 1); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_leading_zeros_ul(unsigned long value, unsigned int actual) { return actual == stdc_leading_zeros_ul(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_leading_ones_ul(unsigned long value, unsigned int actual) { return actual == stdc_leading_ones_ul(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_trailing_zeros_ul(unsigned long value, unsigned int actual) { return actual == stdc_trailing_zeros_ul(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_trailing_ones_ul(unsigned long value, unsigned int actual) { return actual == stdc_trailing_ones_ul(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_leading_zero_ul(unsigned long value, unsigned int actual) { return actual == stdc_first_leading_zero_ul(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_leading_one_ul(unsigned long value, unsigned int actual) { return actual == stdc_first_leading_one_ul(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_trailing_zero_ul(unsigned long value, unsigned int actual) { return actual == stdc_first_trailing_zero_ul(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_trailing_one_ul(unsigned long value, unsigned int actual) { return actual == stdc_first_trailing_one_ul(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_count_zeros_ul(unsigned long value, unsigned int actual) { return actual == stdc_count_zeros_ul(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_count_ones_ul(unsigned long value, unsigned int actual) { return actual == stdc_count_ones_ul(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_has_single_bit_ul(unsigned long value, _Bool actual) { return actual == stdc_has_single_bit_ul(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_bit_width_ul(unsigned long value, unsigned int actual) { return actual == stdc_bit_width_ul(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_bit_floor_ul(unsigned long value, unsigned long actual) { return actual == stdc_bit_floor_ul(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_bit_ceil_ul(unsigned long value, unsigned long actual) { return actual == stdc_bit_ceil_ul(value); }

// Supply the highest native power of two without assuming an integer width.
static inline unsigned long long fixture_ULongLong(void) { return (unsigned long long)((unsigned long long)~(unsigned long long)0 / 2 + 1); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_leading_zeros_ull(unsigned long long value, unsigned int actual) { return actual == stdc_leading_zeros_ull(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_leading_ones_ull(unsigned long long value, unsigned int actual) { return actual == stdc_leading_ones_ull(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_trailing_zeros_ull(unsigned long long value, unsigned int actual) { return actual == stdc_trailing_zeros_ull(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_trailing_ones_ull(unsigned long long value, unsigned int actual) { return actual == stdc_trailing_ones_ull(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_leading_zero_ull(unsigned long long value, unsigned int actual) { return actual == stdc_first_leading_zero_ull(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_leading_one_ull(unsigned long long value, unsigned int actual) { return actual == stdc_first_leading_one_ull(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_trailing_zero_ull(unsigned long long value, unsigned int actual) { return actual == stdc_first_trailing_zero_ull(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_first_trailing_one_ull(unsigned long long value, unsigned int actual) { return actual == stdc_first_trailing_one_ull(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_count_zeros_ull(unsigned long long value, unsigned int actual) { return actual == stdc_count_zeros_ull(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_count_ones_ull(unsigned long long value, unsigned int actual) { return actual == stdc_count_ones_ull(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_has_single_bit_ull(unsigned long long value, _Bool actual) { return actual == stdc_has_single_bit_ull(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_bit_width_ull(unsigned long long value, unsigned int actual) { return actual == stdc_bit_width_ull(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_bit_floor_ull(unsigned long long value, unsigned long long actual) { return actual == stdc_bit_floor_ull(value); }
// Compare this typed operation with the selected native header expression.
static inline _Bool check_stdc_bit_ceil_ull(unsigned long long value, unsigned long long actual) { return actual == stdc_bit_ceil_ull(value); }

#ifdef TEST_MEMBER
// Read one selected native macro for the grouped Wove comparison.
static inline long fixture_version(void) { return (long)TEST_MEMBER; }
#endif

#ifdef TEST_MEMBER
// Read one selected native macro for the grouped Wove comparison.
static inline int fixture_endian(void) { return (int)TEST_MEMBER; }
#endif
