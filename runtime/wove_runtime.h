// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WVRT_RUNTIME_H
#define WVRT_RUNTIME_H

#include <stdbool.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
	const char *wvrt_file;
	int wvrt_line;
	int wvrt_column;
} wvrt_location;

typedef struct WvrtArray {
	void *wvrt_items;
	uint32_t wvrt_length;
	size_t wvrt_element_size;
	void (*wvrt_drop_element)(void *);
	// Borrowed bridge stubs initialize only the leading items, length, and size.
	uint32_t wvrt_capacity;
	// Only shared handles adjust this count. Exclusive owners still drop directly.
	_Atomic uint32_t wvrt_references;
	size_t wvrt_element_alignment;
} wvrt_array;
typedef struct { const void *wvrt_items; uint32_t wvrt_length; size_t wvrt_element_size; } wvrt_slice;
typedef struct { void *wvrt_items; uint32_t wvrt_length; size_t wvrt_element_size; } wvrt_mut_slice;
// All arguments name captured temporaries. Only the selected branch subtracts
// pointers, using the original element type and the bridge's same-array proof.
#define wvrt_native_position(T, cursor, source, present) \
	(wvrt_position_ready((cursor), (source), (present)) ? \
		wvrt_position_distance((const T *)(cursor) - (const T *)(source).wvrt_items, \
			(source).wvrt_length, (present)) : 0u)
void wvrt_check_array_match(const void *cursor, wvrt_slice source, uint32_t count,
	int32_t file, uint32_t start, uint32_t end);
bool wvrt_position_ready(const void *cursor, wvrt_slice source, bool *present);
uint32_t wvrt_position_distance(ptrdiff_t distance, uint32_t length, bool *present);

// A trusted original-window projection reports presence separately from every u32 position.
uint32_t wvrt_native_byte_position(const void *cursor, wvrt_slice source, bool *present);
uint32_t wvrt_native_char_position(const void *cursor, wvrt_slice source, bool *present);

// Optional views keep presence separate from every valid payload length.
typedef struct { bool wvrt_present; wvrt_slice wvrt_value; } wvrt_optional_slice;
typedef struct { bool wvrt_present; wvrt_mut_slice wvrt_value; } wvrt_optional_mut_slice;

// Wide integers use the target's native signed and unsigned __int128 ABI.
#if defined(__SIZEOF_INT128__)
#define WVRT_HAS_INT128 1
__extension__ typedef __int128 wvrt_i128;
__extension__ typedef unsigned __int128 wvrt_u128;

// Assemble integer constant expressions from portable 64-bit values.
#define WVRT_U128_C(high, low) (((wvrt_u128)(high) << 64) | (wvrt_u128)(low))
#define WVRT_I128_C(high, low) ((wvrt_i128)WVRT_U128_C(high, low))
#define WVRT_I128_NEG_C(high, low) (-(wvrt_i128)(WVRT_U128_C(high, low) - 1) - 1)

int32_t wvrt_clz128(wvrt_u128 wvrt_value);
int32_t wvrt_ctz128(wvrt_u128 wvrt_value);
int32_t wvrt_popcnt128(wvrt_u128 wvrt_value);

wvrt_i128 wvrt_i128_from_wrapped_bits(wvrt_u128 wvrt_bits);
wvrt_i128 wvrt_i128_shift_at_span(wvrt_i128 wvrt_value, int32_t wvrt_count, bool wvrt_right,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_u128 wvrt_u128_shift_at_span(wvrt_u128 wvrt_value, int32_t wvrt_count, bool wvrt_right,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_i128 wvrt_i128_rotate_at_span(wvrt_i128 wvrt_value, int32_t wvrt_count, bool wvrt_right,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_u128 wvrt_u128_rotate_at_span(wvrt_u128 wvrt_value, int32_t wvrt_count, bool wvrt_right,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_u128 wvrt_u128_from_bytes(wvrt_slice wvrt_view, int32_t wvrt_width, bool wvrt_big_endian,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_i128 wvrt_i128_from_bytes(wvrt_slice wvrt_view, int32_t wvrt_width, bool wvrt_big_endian,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
#endif

// The compiler probes the target's C23 wide-integer ABI before using these types.
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L && defined(__BITINT_MAXWIDTH__) && __BITINT_MAXWIDTH__ >= 256
#define WVRT_HAS_INT256 1
typedef signed _BitInt(256) wvrt_i256;
typedef unsigned _BitInt(256) wvrt_u256;

int32_t wvrt_clz256(wvrt_u256 wvrt_value);
int32_t wvrt_ctz256(wvrt_u256 wvrt_value);
int32_t wvrt_popcnt256(wvrt_u256 wvrt_value);
wvrt_i256 wvrt_i256_shift_at_span(wvrt_i256 wvrt_value, int32_t wvrt_count, bool wvrt_right,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_u256 wvrt_u256_shift_at_span(wvrt_u256 wvrt_value, int32_t wvrt_count, bool wvrt_right,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_i256 wvrt_i256_rotate_at_span(wvrt_i256 wvrt_value, int32_t wvrt_count, bool wvrt_right,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_u256 wvrt_u256_rotate_at_span(wvrt_u256 wvrt_value, int32_t wvrt_count, bool wvrt_right,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
#endif

// Exact native floating representations and checked numerical conversions.
float wvrt_f32_from_bits(uint32_t wvrtbits);
uint32_t wvrt_f32_to_bits(float wvrtvalue);
double wvrt_f64_from_bits(uint64_t wvrtbits);
uint64_t wvrt_f64_to_bits(double wvrtvalue);
double wvrt_float_to_integer(double wvrtvalue, double wvrtlower, double wvrtupper,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend);
float wvrt_f32_narrow(double wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend);

// Half operations use the native binary16 ABI when the C target exposes it.
#if defined(__FLT16_MANT_DIG__) && __FLT16_MANT_DIG__ == 11
#define WVRT_HAS_F16 1
_Float16 wvrt_f16_from_bits(uint16_t wvrtbits);
uint16_t wvrt_f16_to_bits(_Float16 wvrtvalue);
_Float16 wvrt_f16_narrow(double wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend);
#endif

// Extended operations use the native long double ABI with a 64-bit significand.
#if defined(__LDBL_MANT_DIG__) && __LDBL_MANT_DIG__ == 64
#define WVRT_HAS_F80 1
long double wvrt_f80_to_integer(long double wvrtvalue, long double wvrtlower, long double wvrtupper,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend);
#ifdef WVRT_HAS_INT256
long double wvrt_i256_to_f80(wvrt_i256 wvrt_value);
long double wvrt_u256_to_f80(wvrt_u256 wvrt_value);

// The signed entry rounds with the final sign already applied.
#define wvrt_int256_to_f80(value) \
	_Generic((value), wvrt_i256: wvrt_i256_to_f80, wvrt_u256: wvrt_u256_to_f80)((value))
#endif
double wvrt_f80_to_f64(long double wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend);
float wvrt_f80_to_f32(long double wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend);
// The half destination also needs the target's binary16 ABI.
#ifdef WVRT_HAS_F16
_Float16 wvrt_f80_to_f16(long double wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend);
#endif
#endif

// Choose a binary128 type and literal suffix that match the target's native ABI.
#if defined(__LDBL_MANT_DIG__) && __LDBL_MANT_DIG__ == 113
typedef long double wvrt_f128;
#define WVRT_F128_LITERAL(wvrt_literal) wvrt_literal##L
#define WVRT_HAS_F128 1
#elif defined(__SIZEOF_FLOAT128__)
typedef __float128 wvrt_f128;
#define WVRT_F128_LITERAL(wvrt_literal) wvrt_literal##Q
#define WVRT_HAS_F128 1
#endif

// Floating narrowing and integer checks retain the native binary128 operand.
#ifdef WVRT_HAS_F128
wvrt_f128 wvrt_f128_to_integer(wvrt_f128 wvrtvalue, wvrt_f128 wvrtlower, wvrt_f128 wvrtupper,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend);
double wvrt_f128_to_f64(wvrt_f128 wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend);
float wvrt_f128_to_f32(wvrt_f128 wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend);
// A target may support binary128 alongside x87 extended precision or binary16.
#ifdef WVRT_HAS_F80
long double wvrt_f128_to_f80(wvrt_f128 wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend);
#endif
#ifdef WVRT_HAS_F16
_Float16 wvrt_f128_to_f16(wvrt_f128 wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend);
#endif
#endif

int wvrt_run_host_entry(int argc, char **argv, int32_t (*entry)(wvrt_slice));

// Lend the host arguments through the same entry ABI in both compilers.
#define WVRT_HOST_ENTRY(entry) \
	int main(int argc, char **argv) { \
		return wvrt_run_host_entry(argc, argv, entry); \
	}

// Lend the original terminated callback path without exposing its terminator.
wvrt_slice wvrt_borrow_callback_path(const char *wvrt_path, int32_t wvrt_file,
	uint32_t wvrt_start, uint32_t wvrt_end);

typedef struct {
	wvrt_slice wvrt_view;
	bool wvrt_checked;
	int32_t wvrt_file;
	uint32_t wvrt_start;
	uint32_t wvrt_end;
	const char *wvrt_value;
} wvrt_cstr_argument;

// Keep earlier call-scoped copies reachable if a later input cannot be prepared.
typedef struct wvrt_c_terminated_link {
	void *copy;
	const struct wvrt_c_terminated_link *prior;
} wvrt_c_terminated_link;

#define WVRT_C_TERMINATED_GROUP(group, bytes) \
	const wvrt_c_terminated_link group##_base = { (bytes), NULL }; \
	const wvrt_c_terminated_link *group = &group##_base

// Copy a checked native-integer view into storage with one extra element.
void *wvrt_c_terminated_array_copy(const wvrt_c_terminated_link *prior,
	wvrt_slice wvrt_view, size_t wvrt_element_size, size_t wvrt_alignment,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
_Noreturn void wvrt_c_terminated_array_embedded_zero(const wvrt_c_terminated_link *prior, void *wvrt_copy,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
uint32_t wvrt_c_terminated_array_offset(const void *wvrt_input, const void *wvrt_end_pointer,
	uint32_t wvrt_length, size_t wvrt_element_size, int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

// Compare and write zero using the element's native integer type.
#define WVRT_C_TERMINATED_ARRAY(name, group, type, view, file, start, end) \
	type *name = \
	__extension__ ({ \
		const wvrt_slice wvrt_array_view = (view); \
		type *wvrt_array_copy = wvrt_c_terminated_array_copy((group), wvrt_array_view, sizeof(type), _Alignof(type), \
			(file), (start), (end)); \
		/* An embedded zero would silently truncate the native argument. */ \
		for (uint32_t wvrt_i = 0; wvrt_i < wvrt_array_view.wvrt_length; ++wvrt_i) { \
			/* Reject the entire prepared copy before entering C. */ \
			if (wvrt_array_copy[wvrt_i] == 0) { \
				wvrt_c_terminated_array_embedded_zero((group), wvrt_array_copy, (file), (start), (end)); \
			} \
		} \
		wvrt_array_copy[wvrt_array_view.wvrt_length] = 0; \
		wvrt_array_copy; \
	}); \
	const wvrt_c_terminated_link name##_link = { (name), (group) }; \
	(group) = &name##_link

char *wvrt_cstr_prepare(wvrt_cstr_argument *wvrt_arguments, size_t wvrt_count);
uint32_t wvrt_cstr_offset(const wvrt_cstr_argument *wvrt_input, const char *wvrt_end);
void wvrt_cstr_copy_back(wvrt_mut_slice wvrt_view, const char *wvrt_value);
void wvrt_cstr_drop(char *wvrt_storage);
// Retain immutable row limits separately from the native table's mutable permutation.
typedef struct {
	char **table;
	char **bounds;
	uint32_t count;
} wvrt_retained_table;

void wvrt_retain_table(wvrt_retained_table *object, wvrt_slice input, int32_t file, uint32_t start, uint32_t end);
char **wvrt_table_for_count(wvrt_retained_table *object, int32_t count, int32_t file, uint32_t start, uint32_t end);
wvrt_array *wvrt_copy_table_suffix(const wvrt_retained_table *object, const char *text, int32_t file, uint32_t start, uint32_t end);

#define WVRT_RETAIN_TABLE(local, input, file, start, end) static wvrt_retained_table local; wvrt_retain_table(&(local), (input), (file), (start), (end))

char *const *wvrt_cstrs_prepare(wvrt_slice wvrt_rows, int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
void wvrt_cstrs_drop(char *const *wvrt_table);

void wvrt_check_c_bytes(wvrt_slice wvrt_view, int64_t wvrt_size, int64_t wvrt_count,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

void wvrt_check_c_nonzero(bool present, int32_t file, uint32_t start, uint32_t end);

void wvrt_check_c_nonnull_byte_pointer(const void *wvrt_pointer, int32_t wvrt_file,
	uint32_t wvrt_start, uint32_t wvrt_end);

void wvrt_check_c_array(wvrt_slice wvrt_view, size_t wvrt_element_size, int64_t wvrt_count,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

void wvrt_check_c_array_ceiling(wvrt_slice wvrt_view, size_t wvrt_element_size, uint64_t wvrt_count,
	bool wvrt_invalid, int32_t wvrt_divisor, int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

void wvrt_check_c_array_positive(wvrt_slice wvrt_view, size_t wvrt_element_size, int64_t wvrt_count,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

void wvrt_check_c_cstr_view(wvrt_slice wvrt_view,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
void wvrt_check_c_cstr_end(wvrt_slice wvrt_view, const void *wvrt_endpoint,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
void wvrt_missing_c_record_range_record(int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
void wvrt_check_c_record_range(wvrt_slice wvrt_view, int64_t wvrt_first, int64_t wvrt_last,
 int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
void wvrt_missing_c_source_pair(int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

// Select validation from original captured flags without reading any unproved endpoint member.
#define WVRT_C_CSTR_END_UNPROVED(flags, bit, source, file, start, end) \
	do { \
		/* The selected unproved branch has no endpoint or owner expression to evaluate. */ \
		if (((flags) & (bit)) != 0) { \
			wvrt_missing_c_source_pair((file), (start), (end)); \
		} else { \
			wvrt_check_c_cstr_view((source), (file), (start), (end)); \
		} \
	} while (0)

// A static exact pair permits one original member load after the captured owner's presence guard.
#define WVRT_C_CSTR_END(type, member, storage, flags, bit, source, file, start, end) \
	do { \
		/* Only this selected, statically proved branch may load the prepared member. */ \
		if (((flags) & (bit)) != 0) { \
			wvrt_check_c_cstr_end((source), \
				((const type *)wvrt_c_storage_prepared_read_data((storage), (file), (start), (end)))->member, \
				(file), (start), (end)); \
		} else { \
			wvrt_check_c_cstr_view((source), (file), (start), (end)); \
		} \
	} while (0)

// Check the already typed zero comparison before an absent array enters native code.
void wvrt_check_c_null_array(bool wvrt_zero, int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

void wvrt_copy_c_array_snapshot_at_span(void *wvrt_destination, const void *wvrt_source, size_t wvrt_bytes,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

// Test the sign without converting unsigned values into a signed domain.
#define WVRT_INTEGER_NEGATIVE(value) ((value) <= 0 && (value) != 0)

// Compare native integers mathematically without applying mixed-sign promotion or narrowing.
#define WVRT_INTEGER_LESS_EQUAL(left, right) \
 __extension__ ({ \
  __auto_type wvrt_order_left = (left); \
  __auto_type wvrt_order_right = (right); \
  const bool wvrt_order_left_negative = WVRT_INTEGER_NEGATIVE(wvrt_order_left); \
  const bool wvrt_order_right_negative = WVRT_INTEGER_NEGATIVE(wvrt_order_right); \
  __typeof__(wvrt_order_right) wvrt_order_converted; \
  bool wvrt_order_result; \
  /* Different signs determine mathematical order independently of native integer rank. */ \
  if (wvrt_order_left_negative != wvrt_order_right_negative) { \
   wvrt_order_result = wvrt_order_left_negative; \
  /* Same-sign conversion overflow lies beyond the destination's corresponding endpoint. */ \
  } else if (__builtin_add_overflow(wvrt_order_left, 0, &wvrt_order_converted)) { \
   wvrt_order_result = wvrt_order_left_negative; \
  /* A fitting conversion compares identical types without losing any original value bits. */ \
  } else { \
   wvrt_order_result = wvrt_order_converted <= wvrt_order_right; \
  } \
  wvrt_order_result; \
 })

// Capture the original count and both authored bounds once before any descriptor-domain reduction.
#define WVRT_NATIVE_COUNT_IN_DOMAIN(count, minimum, maximum) \
 __extension__ ({ \
  __auto_type wvrt_domain_count = (count); \
  __auto_type wvrt_domain_minimum = (minimum); \
  __auto_type wvrt_domain_maximum = (maximum); \
  WVRT_INTEGER_LESS_EQUAL(wvrt_domain_minimum, wvrt_domain_count) && \
   WVRT_INTEGER_LESS_EQUAL(wvrt_domain_count, wvrt_domain_maximum); \
 })

// Keep the fixed element alignment and one attempt flag in the same private static object.
#define WVRT_PROCESS_STORAGE(Type, name) static struct { Type data; bool attempted; } name; (void)&(name)

// Check the captured extent and spend the object before exposing its native address.
void *wvrt_start_storage(void *data, size_t capacity, bool *attempted, uintmax_t bytes,
	uint32_t minimum, int32_t file, uint32_t start, uint32_t end);

#define WVRT_START_STORAGE(slot, count, minimum, file, start, end) \
	wvrt_start_storage((slot).data.wvrt_items, sizeof((slot).data.wvrt_items), \
		&(slot).attempted, (uintmax_t)(count), (minimum), (file), (start), (end))

// Check the inline bytes before the native scan, and the original integer before conversion.
#define WVRT_RECORD_LENGTH(record, member, file, start, end, operation) \
	__extension__ ({ \
		WVRT_CHECK_NONEMPTY_CSTR((record)->member, file, start, end); \
		__auto_type wvrt_measured = (operation); \
		_Static_assert(sizeof(wvrt_measured) <= sizeof(uintmax_t), "record length requires a representable native integer"); \
		wvrt_check_c_field(wvrt_measured > 0 && (uintmax_t)wvrt_measured <= sizeof(*(record)), file, start, end); \
		wvrt_measured; \
	})

// Require native byte elements and use the real inline field size, including room for the terminator.
#define WVRT_CHECK_NONEMPTY_CSTR(field, file, start, end) do { \
	_Static_assert(sizeof((field)[0]) == 1, "terminated input requires byte elements"); \
	wvrt_check_nonempty_cstr((field), sizeof(field), (file), (start), (end)); \
} while (0)
void wvrt_check_nonempty_cstr(const void *, size_t, int32_t, uint32_t, uint32_t);
void wvrt_check_c_field(int valid, int32_t file, uint32_t start, uint32_t end);
_Noreturn void wvrt_record_capacity_trap(int32_t file, uint32_t start, uint32_t end);

// Read each submitted count before the call can replace it with a reported length.
#define wvrt_check_c_buffers(items, count, row_type, pointer, length, storage_type, file, start, end) \
	do { \
		const row_type *wvrt_rows = (items); \
		const size_t wvrt_submitted = (count); \
		/* The outer descriptor already proved this prefix accessible. */ \
		for (size_t wvrt_i = 0; wvrt_i < wvrt_submitted; ++wvrt_i) { \
			const size_t wvrt_capacity = wvrt_rows[wvrt_i].pointer ? sizeof(storage_type) : 0; \
			size_t wvrt_bytes; \
			/* Null storage has zero capacity even when the previous call reported a length. */ \
			if (__builtin_add_overflow(wvrt_rows[wvrt_i].length, 0, &wvrt_bytes) || wvrt_bytes > wvrt_capacity) { \
				wvrt_record_capacity_trap((file), (start), (end)); \
			} \
		} \
	} while (0)

// Compare a native in/out byte count before the call changes the original length.
#define wvrt_check_c_record_capacity(record, length, file, start, end) \
	__extension__ ({ \
		__auto_type wvrt_count = *(length); \
		size_t wvrt_bytes; \
		/* Reject negative and unrepresentable counts before comparing native sizes. */ \
		if (__builtin_add_overflow(wvrt_count, 0, &wvrt_bytes) || wvrt_bytes > sizeof(*(record))) { \
			wvrt_record_capacity_trap((file), (start), (end)); \
		} \
	})

// Preserve both native counts on the original binding, outside the record layout.
#define wvrt_prefix_local(local) \
	struct { size_t offered, reported; } wvrt_prefix_##local __attribute__((unused)) = {0, 0}

// The ordinary capacity guard validates the captured count before narrowing.
#define wvrt_prefix_offer(local, record, length, file, start, end) \
	do { \
		wvrt_check_c_record_capacity(record, length, file, start, end); \
		wvrt_prefix_##local.offered = (size_t)*(length); \
	} while (0)

// Failed calls do not promise an initialized length. Never inspect it on that edge.
#define wvrt_prefix_commit(local, length, success) \
	do { \
		size_t wvrt_returned; \
		if (!(success) || __builtin_add_overflow(*(length), 0, &wvrt_returned)) { \
			wvrt_prefix_##local.reported = 0; \
		} else { \
			wvrt_prefix_##local.reported = wvrt_returned; \
		} \
	} while (0)

// Account for padding before each field, even when testing a tag or embedded size.
#define wvrt_prefix_fits(local, member) \
	(__builtin_offsetof(__typeof__(local), member) + sizeof((local).member) <= wvrt_prefix_##local.offered && \
	 __builtin_offsetof(__typeof__(local), member) + sizeof((local).member) <= wvrt_prefix_##local.reported)

// A truncated result can still supply an individual complete field.
#define wvrt_prefix_field(local, member, file, start, end) \
	__extension__ ({ \
		if (!wvrt_prefix_fits(local, member)) wvrt_record_capacity_trap(file, start, end); \
		(local).member; \
	})

// Forward only a complete result with an unchanged byte count and a matching native layout.
#define wvrt_prefix_input(local, count, matches, file, start, end) \
	do { \
		size_t wvrt_count; \
		if (__builtin_add_overflow((count), 0, &wvrt_count) || !wvrt_count || \
		    wvrt_count != wvrt_prefix_##local.reported || wvrt_count > wvrt_prefix_##local.offered || \
		    wvrt_count > sizeof(local) || !(matches)) wvrt_record_capacity_trap(file, start, end); \
	} while (0)

// Type names are used only for native sizing. No new view of the bytes is formed.
#define wvrt_prefix_case(local, member, tag, type) \
	(wvrt_prefix_fits(local, member) && (local).member == (tag) && wvrt_prefix_##local.reported == sizeof(type))

// Some layouts carry a second byte count inside the returned record.
#define wvrt_prefix_length(local, member) \
	__extension__ ({ \
		size_t wvrt_embedded; \
		wvrt_prefix_fits(local, member) && !__builtin_add_overflow((local).member, 0, &wvrt_embedded) && \
			wvrt_embedded == wvrt_prefix_##local.reported; \
	})

// Reduce a native product to the slice's u32 domain while retaining failure priority.
#define wvrt_check_c_bytes_native(view, size, count, file, start, end) \
	__extension__ ({ \
		__auto_type wvrt_size = (size); \
		__auto_type wvrt_count = (count); \
		uint32_t wvrt_product; \
		int64_t wvrt_extent; \
		/* A negative factor is invalid even when the product would be zero. */ \
		if (WVRT_INTEGER_NEGATIVE(wvrt_size) || WVRT_INTEGER_NEGATIVE(wvrt_count)) { \
			wvrt_extent = -1; \
		/* A product above UINT32_MAX exceeds every valid slice length. */ \
		} else if (__builtin_mul_overflow(wvrt_size, wvrt_count, &wvrt_product)) { \
			wvrt_extent = (int64_t)UINT32_MAX + 1; \
		/* Forward a fitting product to the shared slice check. */ \
		} else { \
			wvrt_extent = wvrt_product; \
		} \
		wvrt_check_c_bytes((view), 1, wvrt_extent, (file), (start), (end)); \
	})

// Reduce one captured native integer without changing its sign or truncating high bits.
#define WVRT_INTEGER_EXTENT(value) \
	__extension__ ({ \
		__auto_type wvrt_dimension = (value); \
		uint32_t wvrt_checked_dimension; \
		int64_t wvrt_extent_result; \
		/* Preserve a negative value before reducing to the descriptor domain. */ \
		if (WVRT_INTEGER_NEGATIVE(wvrt_dimension)) { \
			wvrt_extent_result = -1; \
		/* Checked conversion covers native aliases and integers wider than uintmax_t. */ \
		} else if (__builtin_add_overflow(wvrt_dimension, 0, &wvrt_checked_dimension)) { \
			wvrt_extent_result = (int64_t)UINT32_MAX + 1; \
		/* A fitting nonnegative dimension retains its exact mathematical value. */ \
		} else { \
			wvrt_extent_result = wvrt_checked_dimension; \
		} \
		wvrt_extent_result; \
	})

// Read one present native record only after its complete original capacity and layout were checked.
#define WVRT_C_RECORD_RANGE(type, first, last, records, source, file, start, end) \
 do { \
  const wvrt_slice wvrt_range_records = (records); \
  const type *wvrt_range_record = (const type *)wvrt_range_records.wvrt_items; \
  const int64_t wvrt_range_first = WVRT_INTEGER_EXTENT(wvrt_range_record->first); \
  const int64_t wvrt_range_last = WVRT_INTEGER_EXTENT(wvrt_range_record->last); \
  wvrt_check_c_record_range((source), wvrt_range_first, wvrt_range_last, (file), (start), (end)); \
 } while (0)

// Forward a named count without narrowing or reinterpreting its signedness.
#define wvrt_check_c_array_native(view, element_size, count, file, start, end) \
	__extension__ ({ \
		const int64_t wvrt_extent = WVRT_INTEGER_EXTENT(count); \
		wvrt_check_c_array((view), (element_size), wvrt_extent, (file), (start), (end)); \
	})

// Reduce the named count once, retaining the native signedness and width checks.
#define wvrt_check_c_array_positive_native(view, element_size, count, file, start, end) \
	wvrt_check_c_array_positive((view), (element_size), WVRT_INTEGER_EXTENT(count), (file), (start), (end))

// Capture the original count at full width before reducing it to a number of elements.
#define wvrt_check_c_array_ceiling_native(view, element_size, count, divisor, file, start, end) \
 __extension__ ({ \
  uint64_t wvrt_amount; \
  const bool wvrt_invalid = __builtin_add_overflow((count), 0, &wvrt_amount); \
  wvrt_check_c_array_ceiling((view), (element_size), wvrt_amount, wvrt_invalid, (divisor), (file), (start), (end)); \
 })

// Reduce the original count once before computing a scaled element requirement.
#define wvrt_check_c_array_scaled_native(view, element_size, count, factor, bias, divisor, file, start, end) \
 __extension__ ({ \
  int64_t wvrt_scaled = WVRT_INTEGER_EXTENT(count); \
  /* Preserve invalid counts for the shared diagnostic before any unsigned arithmetic. */ \
  if (wvrt_scaled >= 0 && wvrt_scaled <= UINT32_MAX) { \
   /* Two u32 factors plus a u32 bias fit in u64, and the divisor is positive. */ \
   const uint64_t wvrt_required = ((uint64_t)wvrt_scaled * (factor) + (bias)) / (divisor); \
   wvrt_scaled = wvrt_required > UINT32_MAX ? (int64_t)UINT32_MAX + 1 : (int64_t)wvrt_required; \
  } \
  wvrt_check_c_array((view), (element_size), wvrt_scaled, (file), (start), (end)); \
 })

// Validate original typed source storage before a bounded zero search.
void wvrt_check_c_zero_source(wvrt_slice wvrt_view, size_t wvrt_element_size,
 int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
// Require a zero inside the captured source and include that element without overflowing.
uint32_t wvrt_c_zero_prefix(uint32_t wvrt_prefix, uint32_t wvrt_length,
 int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

// Reject a negative count at its authored operand without narrowing a large positive native value.
int64_t wvrt_c_zero_count(int64_t wvrt_count, int32_t wvrt_file,
 uint32_t wvrt_start, uint32_t wvrt_end);
#define WVRT_C_ZERO_COUNT(count, file, start, end) \
 wvrt_c_zero_count(WVRT_INTEGER_EXTENT(count), (file), (start), (end))

// Counted access still requires original nonnull storage, even when it reads no elements.
void wvrt_check_c_bounded_zero_source(wvrt_slice wvrt_view, size_t wvrt_element_size,
 int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

// Reject omitted variadic arguments before native code can read a missing operand.
void wvrt_check_c_omitted_tail(uintmax_t flags, uintmax_t mask, int32_t file,
 uint32_t start, uint32_t end);

// Require an in-view match before an unbounded native search.
void wvrt_require_c_byte(wvrt_slice view, int character, int32_t file, uint32_t start, uint32_t end);
// Count through the first matching byte, or require the original count.
uint32_t wvrt_c_byte_prefix(wvrt_slice view, int character, int64_t count,
 int32_t file, uint32_t start, uint32_t end);
// A count of zero still requires genuine writable backing.
void wvrt_check_c_byte_destination(wvrt_slice view, uint32_t prefix,
 int32_t file, uint32_t start, uint32_t end);

// Search typed elements within an already validated window; zero bytes inside wide values do not terminate it.
#define WVRT_C_ZERO_SEARCH(type, view, limit) WVRT_C_ZERO_ELEMENTS(type, (view).wvrt_items, limit)
#define WVRT_C_ZERO_ELEMENTS(type, items, limit) \
 __extension__ ({ \
  const type *wvrt_search_items = (const type *)(items); \
  const uint32_t wvrt_search_limit = (limit); \
  uint32_t wvrt_search_count = 0; \
  /* The short circuit also guarantees that a zero limit performs no element load. */ \
  while (wvrt_search_count < wvrt_search_limit && wvrt_search_items[wvrt_search_count] != 0) { \
   ++wvrt_search_count; \
  } \
  wvrt_search_count; \
 })

// Search original typed elements once, returning the first zero-inclusive element requirement.
#define WVRT_C_THROUGH_ZERO(type, view, file, start, end) \
 __extension__ ({ \
  const wvrt_slice wvrt_zero_view = (view); \
  wvrt_check_c_zero_source(wvrt_zero_view, sizeof(type), (file), (start), (end)); \
  const uint32_t wvrt_zero_count = WVRT_C_ZERO_SEARCH(type, wvrt_zero_view, wvrt_zero_view.wvrt_length); \
  wvrt_c_zero_prefix(wvrt_zero_count, wvrt_zero_view.wvrt_length, (file), (start), (end)); \
 })

// Bound the search by the original count, accepting either an earlier zero or exactly that many elements.
#define WVRT_C_BOUNDED_ZERO(type, view, count, file, start, end) \
 __extension__ ({ \
  const wvrt_slice wvrt_bounded_view = (view); \
  const int64_t wvrt_bounded_count = (count); \
  wvrt_check_c_bounded_zero_source(wvrt_bounded_view, sizeof(type), (file), (start), (end)); \
  const uint32_t wvrt_bounded_limit = wvrt_bounded_count < (int64_t)wvrt_bounded_view.wvrt_length \
   ? (uint32_t)wvrt_bounded_count : wvrt_bounded_view.wvrt_length; \
  const uint32_t wvrt_bounded_prefix = WVRT_C_ZERO_SEARCH(type, wvrt_bounded_view, wvrt_bounded_limit); \
  /* Exhaustion is invalid only when neither a zero nor the original count stopped the search. */ \
  if ((int64_t)wvrt_bounded_prefix < wvrt_bounded_count) { \
   (void)wvrt_c_zero_prefix(wvrt_bounded_prefix, wvrt_bounded_view.wvrt_length, (file), (start), (end)); \
  } \
  wvrt_bounded_prefix; \
 })

// Cap possible access in the descriptor domain; negative requests explicitly require the full cap.
#define wvrt_check_c_array_negative_cap_native(view, element_size, count, cap, file, start, end) \
 __extension__ ({ \
  const int64_t wvrt_capped_count = WVRT_INTEGER_EXTENT(count); \
  const uint32_t wvrt_access_cap = (cap); \
  const int64_t wvrt_capped_access = wvrt_capped_count < 0 || wvrt_capped_count > (int64_t)wvrt_access_cap \
   ? (int64_t)wvrt_access_cap : wvrt_capped_count; \
  wvrt_check_c_array((view), (element_size), wvrt_capped_access, (file), (start), (end)); \
 })

// Check initialized spare elements only after the original prefix has passed its full-width checks.
void wvrt_check_c_array_spare(wvrt_slice wvrt_view, uint32_t wvrt_count, uint32_t wvrt_spare,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

// Capture the original descriptor and count once, then compare the margin in the remaining descriptor domain.
#define wvrt_check_c_array_spare_native(view, element_size, count, spare, file, start, end) \
	__extension__ ({ \
		const wvrt_slice wvrt_spare_view = (view); \
		const int64_t wvrt_spare_count = WVRT_INTEGER_EXTENT(count); \
		wvrt_check_c_array(wvrt_spare_view, (element_size), wvrt_spare_count, (file), (start), (end)); \
		wvrt_check_c_array_spare(wvrt_spare_view, (uint32_t)wvrt_spare_count, (spare), (file), (start), (end)); \
	})

// Reject a mismatched caller width before any native operation can observe elements.
void wvrt_check_c_element_size(bool wvrt_valid, int32_t wvrt_file,
	uint32_t wvrt_start, uint32_t wvrt_end);

// Preserve native sign/high bits while comparing with target-native sizeof, without narrowing.
#define wvrt_check_c_element_size_native(width, expected, active, file, start, end) \
	__extension__ ({ \
		size_t wvrt_element_width = 0; \
		const bool wvrt_width_valid = !(active) || \
			(!__builtin_add_overflow((width), 0, &wvrt_element_width) && \
			 wvrt_element_width == (expected)); \
		wvrt_check_c_element_size(wvrt_width_valid, (file), (start), (end)); \
	})

// A scaled prefix fits when count * factor + bias is less than (bytes + 1) * divisor.
// Invert the inequality before scaling. Both coefficients are positive and the
// largest exclusive limit is 2^32 * (2^32 - 1), which fits in uint64_t.
#define wvrt_check_c_scaled_object_native(count, bytes, factor, bias, divisor, file, start, end) \
	__extension__ ({ \
		uint32_t wvrt_units = 0; \
		const uint64_t wvrt_bound = (uint64_t)(bytes) > UINT32_MAX ? UINT32_MAX : (uint64_t)(bytes); \
		const uint64_t wvrt_max = (wvrt_bound + 1) * (divisor) - 1; \
		const bool wvrt_fits = !__builtin_add_overflow((count), 0, &wvrt_units) && \
			wvrt_max >= (bias) && wvrt_units <= (wvrt_max - (bias)) / (factor); \
		wvrt_check_c_element_size(wvrt_fits, (file), (start), (end)); \
	})

// Validate snapshot dimensions before invoking the native producer.
uint32_t wvrt_snapshot_extent_at_span(int64_t extent, int32_t file, uint32_t start, uint32_t end);
#define wvrt_snapshot_extent(value, file, start, end) \
	wvrt_snapshot_extent_at_span(WVRT_INTEGER_EXTENT(value), (file), (start), (end))

// Interpret an explicitly declared acquisition failure only at presence checks.
// Keep the original value untouched in every native owner slot.
static inline const volatile void *wvrt_handle_minus_one(const volatile void *handle) {
	return handle == (const volatile void *)(intptr_t)-1 ? NULL : handle;
}

void wvrt_check_c_handle(const volatile void *wvrt_handle, int32_t wvrt_file,
	uint32_t wvrt_start, uint32_t wvrt_end);
// Only the captured cursor advances. The original owner stays at the head.
#define WVRT_LINKED_RECORDS(cursor, link) for (; (cursor) != NULL; (cursor) = (cursor)->link)
// Never publish the sentinel or advance beyond it.
#define WVRT_TERMINATED_RECORDS(cursor, key) for (; (cursor) != NULL && (cursor)->key != 0; ++(cursor))

// A failed output may be indeterminate. Overwrite it through its exact native slot without reading it.
#define WVRT_C_HANDLE_FINISH_INIT(slot, inactive) ((inactive) ? (void)(*(slot) = 0) : (void)0)

void wvrt_check_c_handle_empty(const volatile void *wvrt_handle, int32_t wvrt_file,
	uint32_t wvrt_start, uint32_t wvrt_end);

typedef struct wvrt_c_storage wvrt_c_storage;

// A successful writer owns the outer table even when there are no rows.
void wvrt_records_finish(wvrt_c_storage *, int32_t);
uint32_t wvrt_records_count(const wvrt_c_storage *);
void wvrt_record_free(void *);

// An inactive slot has no readable table. Capture a successful count once per loop.
#define WVRT_COUNTED_RECORDS(slot) \
	for (uint32_t slot##_row = 0, slot##_count = wvrt_records_count(slot); slot##_row < slot##_count; ++slot##_row)
#define WVRT_RECORD_AT(type, slot) ((*(type *)wvrt_c_storage_data(slot))[slot##_row])
// Read the actual table through its declared pointer type only after successful publication.
#define WVRT_RECORDS_DROP(type, slot) do { \
	wvrt_c_storage *wvrt_owner = (slot); \
	if (wvrt_c_storage_active(wvrt_owner)) { \
		type wvrt_rows = *(type *)wvrt_c_storage_data(wvrt_owner); \
		WVRT_COUNTED_RECORDS(wvrt_owner) wvrt_record_free(wvrt_rows[wvrt_owner_row]); \
		wvrt_record_free(wvrt_rows); \
	} \
	wvrt_c_storage_free(wvrt_owner); \
} while (0)

// Apply the stricter of fundamental and natural alignment to this object only.
#define WVRT_ALIGN_MAX(type) _Alignas(max_align_t) _Alignas(type)

// Direct local loans may use the actual declaration's stronger alignment.
#define WVRT_SELECTED_LOCAL_POINTER(object, carrier, address) \
	WVRT_SELECTED_ALIGNED(carrier, address, __alignof__(object))

// A command may reinterpret a complete native object only at a compatible alignment.
#define WVRT_SELECTED_POINTER(carrier, address) \
	WVRT_SELECTED_ALIGNED(carrier, address, _Alignof(__typeof__(*(address))))
#define WVRT_SELECTED_ALIGNED(carrier, address, alignment) \
	__extension__ ({ \
		_Static_assert((alignment) >= _Alignof(__typeof__(*(carrier)0)), \
			"selected storage is underaligned for native carrier"); \
		(carrier)(address); \
	})

// Keep the caller's initialized count independent of native updates until the closing operation publishes it.
typedef struct {
	wvrt_c_storage *slot;
	size_t *count;
	size_t previous;
} wvrt_deferred_output;
wvrt_deferred_output wvrt_output_begin(wvrt_c_storage *, size_t *, int32_t, uint32_t, uint32_t);
void wvrt_output_setup(wvrt_deferred_output, const void *);
int wvrt_output_end(wvrt_deferred_output, int);
uint32_t wvrt_output_count(wvrt_c_storage *, int32_t, uint32_t, uint32_t);

// Use the checked original pointer type and a captured index. A byte reads the unsigned representation of char.
void *wvrt_output_at(wvrt_c_storage *, uint64_t, size_t, int32_t, uint32_t, uint32_t);
#define WVRT_OUTPUT_LOAD(type, slot, index, file, start, end) \
	((*(type *)wvrt_output_at((slot), (index), sizeof(*(type)0), (file), (start), (end)))[(index)])
#define WVRT_OUTPUT_BYTE(type, slot, index, file, start, end) \
	((uint8_t)WVRT_OUTPUT_LOAD(type, slot, index, file, start, end))

// Only a successful close transfers the typed allocation, including an empty result.
#define WVRT_ELEMENTS_DROP(type, slot) do { \
	wvrt_c_storage *wvrt_owner = (slot); \
	if (wvrt_c_storage_active(wvrt_owner)) wvrt_record_free(*(type *)wvrt_c_storage_data(wvrt_owner)); \
	wvrt_c_storage_free(wvrt_owner); \
} while (0)

// A reusable native byte allocation tracks its original capacity separately from readable bytes.
_Bool wvrt_slot_present(const wvrt_c_storage *);
void wvrt_allocated_prepare(wvrt_c_storage *, const size_t *, int32_t, uint32_t, uint32_t);
void wvrt_allocated_finish(wvrt_c_storage *, const size_t *, intmax_t);

// A native integer prefix precedes exactly the caller's payload. Both operands are captured.
wvrt_c_storage *wvrt_prefix_new(size_t, size_t, uint32_t, int32_t, uint32_t, uint32_t);
_Noreturn void wvrt_prefix_range(int32_t, uint32_t, uint32_t);
void wvrt_prefix_check(wvrt_c_storage *, uint32_t, int32_t, uint32_t, uint32_t);
void wvrt_prefix_receive(wvrt_c_storage *, uint32_t, int32_t, uint32_t, uint32_t);
void wvrt_prefix_finish(wvrt_c_storage *, uint32_t);
void wvrt_prefix_fill(wvrt_c_storage *, const void *, wvrt_slice);
#define WVRT_PREFIX_NEW(type, capacity, file, start, end) \
	wvrt_prefix_new(sizeof(type), _Alignof(type), (capacity), (file), (start), (end))

// Check the original integer before conversion, including negative and extended-width counts.
#define WVRT_PREFIX_BOUND(check, owner, count, file, start, end) \
	do { \
		uint32_t wvrt_bound; \
		/* The storage capacity is always a Wove u32. */ \
		if (__builtin_add_overflow((count), 0, &wvrt_bound)) { \
			wvrt_record_capacity_trap((file), (start), (end)); \
		} \
		check((owner), wvrt_bound, (file), (start), (end)); \
	} while (0)
#define WVRT_PREFIX_CHECK(...) WVRT_PREFIX_BOUND(wvrt_prefix_check, __VA_ARGS__)
#define WVRT_PREFIX_RECEIVE(...) WVRT_PREFIX_BOUND(wvrt_prefix_receive, __VA_ARGS__)

// Only publish a count representable by the allocation, including zero.
#define WVRT_PREFIX_FINISH(owner, result) \
	do { \
		uint32_t wvrt_received; \
		/* A negative result leaves the destination inactive. */ \
		if (!__builtin_add_overflow((result), 0, &wvrt_received)) { \
			wvrt_prefix_finish((owner), wvrt_received); \
		} \
	} while (0)

// Check the conversion before creating the owner or lending any payload bytes.
#define WVRT_PREFIX_COPY(type, prefix, payload, file, start, end) \
	__extension__ ({ \
		type wvrt_header; \
		/* Preserve the entire prefix or reject the narrowing. */ \
		if (__builtin_add_overflow((prefix), 0, &wvrt_header)) { \
			wvrt_prefix_range((file), (start), (end)); \
		} \
		wvrt_c_storage *wvrt_message = WVRT_PREFIX_NEW(type, (payload).wvrt_length, file, start, end); \
		wvrt_prefix_fill(wvrt_message, &wvrt_header, (payload)); \
		wvrt_message; \
	})

// Fetch an initialized native prefix or its current valid payload size without exposing a pointer.
#define WVRT_PREFIX_READ(type, owner, file, start, end) \
	(wvrt_c_storage_access((owner), 0, (file), (start), (end)), (int64_t)*(const type *)wvrt_c_storage_data(owner))
// Reserve the owner before evaluating the native acquisition so allocation failure cannot leak an address.
size_t wvrt_bit_bytes(int32_t, size_t, int32_t, uint32_t, uint32_t);
wvrt_c_storage *wvrt_bit_reserve(int32_t, size_t, size_t, size_t, int32_t, uint32_t, uint32_t);
wvrt_c_storage *wvrt_bit_publish(wvrt_c_storage *, _Bool);
void wvrt_bit_check(wvrt_c_storage *, size_t, const wvrt_c_storage *, int32_t, uint32_t, uint32_t);
void wvrt_bit_read(const wvrt_c_storage *, int32_t, uint32_t, uint32_t);
void wvrt_bit_index(const wvrt_c_storage *, int32_t, int32_t, uint32_t, uint32_t);
void wvrt_bit_query(wvrt_c_storage *, int32_t, uint32_t, uint32_t);
void wvrt_bit_report(wvrt_c_storage *, int);
void wvrt_bit_written(wvrt_c_storage *);

#define WVRT_BIT_NEW(type, unit, bits, file, start, end, call) \
	__extension__ ({ \
		wvrt_c_storage *wvrt_slot = wvrt_bit_reserve((bits), sizeof(unit), sizeof(type), _Alignof(type), (file), (start), (end)); \
		type wvrt_ptr = (call); \
		*(type *)wvrt_c_storage_data(wvrt_slot) = wvrt_ptr; \
		wvrt_bit_publish(wvrt_slot, wvrt_ptr != NULL); \
	})

wvrt_c_storage *wvrt_region_reserve(size_t, int32_t, uint32_t, uint32_t);
wvrt_c_storage *wvrt_region_publish(wvrt_c_storage *, void *);
void *wvrt_region_address(const wvrt_c_storage *);
size_t wvrt_region_size(const wvrt_c_storage *);
void wvrt_region_release(wvrt_c_storage *, int);
void *wvrt_allocation_end(void *, uintmax_t, int32_t, int32_t, uint32_t, uint32_t);
void wvrt_allocation_alignment(const void *, size_t, int32_t, int32_t, uint32_t, uint32_t);
void wvrt_region_limit(wvrt_c_storage *, size_t, int32_t, uint32_t, uint32_t);
void wvrt_region_exact(wvrt_c_storage *, size_t, int32_t, uint32_t, uint32_t);
void wvrt_region_flags(unsigned int, unsigned int, int32_t, uint32_t, uint32_t);
void wvrt_region_allowed(unsigned int, unsigned int, int32_t, uint32_t, uint32_t);
#define WVRT_REGION_NEW(length, file, start, end, call) \
	__extension__ ({ \
		wvrt_c_storage *wvrt_slot = wvrt_region_reserve((length), (file), (start), (end)); \
		wvrt_region_publish(wvrt_slot, (call)); \
	})

// Reserve the replacement before entry and retire the original only on native success.
#define WVRT_REGION_REPLACE(previous, length, file, start, end, call) \
	__extension__ ({ \
		wvrt_c_storage *wvrt_old = (previous); \
		size_t wvrt_new_size = (length); \
		if (!wvrt_region_size(wvrt_old) || !wvrt_new_size) wvrt_record_capacity_trap((file), (start), (end)); \
		wvrt_c_storage *wvrt_next = WVRT_REGION_NEW(wvrt_new_size, file, start, end, call); \
		if (wvrt_c_storage_active(wvrt_next)) wvrt_region_release(wvrt_old, 0); \
		wvrt_next; \
	})

// These two arguments are used together only for automatic whole-region cleanup.
#define WVRT_REGION_ARGUMENTS(owner) (*(void **)wvrt_c_storage_data(owner)), wvrt_region_size(owner)

// Use the declared byte-tail members and their actual native layout.
#define WVRT_C_TAIL_ALLOC(type, count, bytes, capacity, file, start, end) \
	__extension__ ({ \
		extern wvrt_c_storage *wvrt_c_storage_new_tail(size_t, size_t, size_t, size_t, uint32_t, \
			int32_t, uint32_t, uint32_t); \
		wvrt_c_storage_new_tail(sizeof(type), _Alignof(type), offsetof(type, bytes), offsetof(type, count), \
			(capacity), (file), (start), (end)); \
	})

// Fetch even a sizing-only native report without expanding the usual runtime ABI.
#define WVRT_C_TAIL_REPORT(storage, file, start, end) \
	__extension__ ({ \
		extern uint32_t wvrt_c_storage_tail_report(const wvrt_c_storage *, int32_t, uint32_t, uint32_t); \
		wvrt_c_storage_tail_report((storage), (file), (start), (end)); \
	})

// Read one byte through the runtime's allocation and native-length checks.
#define WVRT_C_TAIL_AT(storage, index, file, start, end) \
	__extension__ ({ \
		extern uint8_t wvrt_c_storage_tail_at(wvrt_c_storage *, uint64_t, int32_t, uint32_t, uint32_t); \
		wvrt_c_storage_tail_at((storage), (index), (file), (start), (end)); \
	})

wvrt_c_storage *wvrt_c_storage_try_new(size_t wvrt_size, size_t wvrt_alignment);
wvrt_c_storage *wvrt_c_storage_local(void *data, int32_t file, uint32_t start, uint32_t end);
wvrt_c_storage *wvrt_c_storage_new(size_t wvrt_size, size_t wvrt_alignment,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
void wvrt_c_storage_access(wvrt_c_storage *wvrt_storage, _Bool wvrt_initializing,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
void wvrt_c_storage_invalidate_init_bit(wvrt_c_storage *wvrt_storage);
void wvrt_c_storage_stage_init_bit(wvrt_c_storage *wvrt_storage, const unsigned char *wvrt_key, bool wvrt_set);
bool wvrt_c_storage_init_bit_set(wvrt_c_storage *wvrt_storage, const unsigned char *wvrt_key,
 int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
void wvrt_vector_capture(const wvrt_c_storage *, int32_t, uint32_t, uint32_t);
void wvrt_vector_reserve(wvrt_c_storage *, size_t);
void wvrt_vector_check(wvrt_c_storage *, int32_t, int32_t, int32_t, int32_t, int32_t,
 int32_t, uint32_t, uint32_t);
size_t wvrt_vector_prepare(wvrt_c_storage *);
void wvrt_vector_finish(wvrt_c_storage *, int32_t, bool, int32_t);
void wvrt_c_storage_consume(wvrt_c_storage *, int32_t, uint32_t, uint32_t);
size_t wvrt_vector_offset(const wvrt_c_storage *, size_t, int32_t, uint32_t, uint32_t);
void wvrt_c_storage_init_check(const wvrt_c_storage *wvrt_storage,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
void wvrt_c_storage_init_prepare(wvrt_c_storage *wvrt_storage);
void wvrt_c_storage_init_read_access(const wvrt_c_storage *wvrt_storage,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
void wvrt_c_storage_prepared_read_access(const wvrt_c_storage *wvrt_storage,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
const void *wvrt_c_storage_prepared_read_data(const wvrt_c_storage *wvrt_storage,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
void wvrt_c_storage_prepared_member(const void *wvrt_pointer,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
// Check presence before loading the exact canonical member, without changing native lifecycle state.
#define WVRT_C_STORAGE_PREPARED_MEMBER(type, member, storage, file, start, end) \
	wvrt_c_storage_prepared_member( \
		((const type *)wvrt_c_storage_prepared_read_data((storage), (file), (start), (end)))->member, \
		(file), (start), (end))
void *wvrt_c_storage_data(wvrt_c_storage *wvrt_storage);
void *wvrt_c_storage_prepare_data(wvrt_c_storage *wvrt_storage,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
const void *wvrt_c_storage_active_data(wvrt_c_storage *wvrt_storage,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
void wvrt_c_storage_check_idle(wvrt_c_storage *owner, int32_t file, uint32_t start, uint32_t end);
void wvrt_c_storage_idle(wvrt_c_storage *owner, int32_t file, uint32_t start, uint32_t end);
void wvrt_c_storage_held(wvrt_c_storage *owner, int32_t file, uint32_t start, uint32_t end);
void wvrt_c_storage_acquired(wvrt_c_storage *owner, _Bool unmatched);
void wvrt_c_storage_released(wvrt_c_storage *owner, _Bool unmatched);
_Bool wvrt_c_storage_active(const wvrt_c_storage *wvrt_storage);
void wvrt_c_storage_finish_init(wvrt_c_storage *wvrt_storage, int32_t wvrt_status);
void wvrt_c_storage_free(wvrt_c_storage *wvrt_storage);

// A moved storage descriptor keeps its native address and its original destruction obligation.
#define wvrt_drop_storage_member(member, destroy, argument) do { \
	wvrt_c_storage *slot = (member); \
	if (wvrt_c_storage_active(slot)) (void)destroy(argument); \
	wvrt_c_storage_free(slot); \
} while (0)

typedef struct {
	const void *wvrt_record;
	wvrt_slice wvrt_bytes;
} wvrt_c_buffered_record;

typedef struct {
	const unsigned char *wvrt_table;
	uint32_t wvrt_length;
	wvrt_slice wvrt_bytes;
} wvrt_c_buffered_strings;

typedef struct {
	const unsigned char *wvrt_table;
	uint32_t wvrt_length;
	wvrt_slice wvrt_bytes;
	uint32_t wvrt_width;
} wvrt_c_buffered_rows;

wvrt_c_buffered_rows wvrt_c_buffered_row_table(wvrt_slice bytes, int32_t width, char *const *table,
	int32_t file, uint32_t start, uint32_t end);
wvrt_slice wvrt_c_buffered_row_load(wvrt_c_buffered_rows rows, uint32_t index,
	int32_t file, uint32_t start, uint32_t end);

// Keep the real pointer slot untouched on failure, even when the callee left it indeterminate.
#define WVRT_RECORD_OUT(call, slot, view, record, buffer, count, file, start, end) \
    __extension__ ({ \
        int32_t wvrt_record_status = (call); \
        if (wvrt_record_status == 0) \
            (view) = wvrt_c_buffered_record_out((record), *(slot), (buffer), (count), (file), (start), (end)); \
        wvrt_record_status; \
    })

wvrt_slice wvrt_c_buffered_record_out(const void *wvrt_storage, const void *wvrt_result,
	wvrt_mut_slice wvrt_scratch, size_t wvrt_extent,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_c_buffered_record wvrt_c_buffered_record_require(const void *wvrt_pointer, wvrt_slice wvrt_bytes,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_slice wvrt_c_buffered_string(wvrt_slice wvrt_bytes, const char *wvrt_value,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_optional_slice wvrt_c_buffered_nullable_string(wvrt_slice wvrt_bytes, const char *wvrt_value,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_c_buffered_strings wvrt_c_buffered_string_table(wvrt_slice wvrt_bytes, char *const *wvrt_table,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
void wvrt_c_buffered_string_table_require_aligned(wvrt_slice wvrt_bytes, char *const *wvrt_table,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_slice wvrt_c_buffered_string_load(wvrt_c_buffered_strings wvrt_strings, uint32_t wvrt_index,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

// Stage declared members from a checked Wove extent for one native call.
#define WVRT_C_RECORD_INPUT_BIND(address, pointer, count, pointer_type, count_type, items, length) \
	__auto_type wvrt_record_input_address = (address); \
	__auto_type wvrt_record_input_old_pointer = wvrt_record_input_address->pointer; \
	__auto_type wvrt_record_input_old_count = wvrt_record_input_address->count; \
	wvrt_record_input_address->pointer = (pointer_type)(items); \
	wvrt_record_input_address->count = (length)

// End the loan while retaining unrelated native changes to the original record.
#define WVRT_C_RECORD_INPUT_RESTORE(pointer, count) \
	wvrt_record_input_address->pointer = wvrt_record_input_old_pointer; \
	wvrt_record_input_address->count = wvrt_record_input_old_count

// Use the selected C layout to initialize only the native reserved prefix.
#define WVRT_CSTR_VECTOR_ALLOC(type, offset, reserved, file, start, end) \
	__extension__ ({ \
		extern size_t wvrt_c_string_vector_offset(int64_t, int32_t, uint32_t, uint32_t); \
		size_t wvrt_reserved = wvrt_c_string_vector_offset((reserved), (file), (start), (end)); \
		wvrt_c_storage *wvrt_owner = wvrt_c_storage_new(sizeof(type), _Alignof(type), (file), (start), (end)); \
		wvrt_vector_reserve(wvrt_owner, wvrt_reserved); \
		((type *)wvrt_c_storage_data(wvrt_owner))->offset = wvrt_reserved; \
		wvrt_owner; \
	})

// Bind the original prefix immediately before the native vector operation.
#define WVRT_VECTOR_PREPARE(type, member, owner) \
	((type *)wvrt_c_storage_data(owner))->member = wvrt_vector_prepare(owner)

// Never fetch a native vector pointer or offset when the count is zero.
#define WVRT_CSTR_VECTOR_VIEW(type, paths, count, offset, owner, file, start, end) \
	__extension__ ({ \
		extern wvrt_slice wvrt_c_string_vector(char *const *, size_t, size_t, int32_t, uint32_t, uint32_t); \
		wvrt_c_storage *wvrt_view_owner = (owner); \
		wvrt_c_storage_access(wvrt_view_owner, 0, (file), (start), (end)); \
		const type *wvrt_result = wvrt_c_storage_data(wvrt_view_owner); \
		size_t wvrt_length = wvrt_result->count; \
		wvrt_c_string_vector(wvrt_length ? wvrt_result->paths : NULL, wvrt_length, \
			wvrt_length ? wvrt_vector_offset(wvrt_view_owner, wvrt_result->offset, (file), (start), (end)) : 0, \
			(file), (start), (end)); \
	})

// Keep the row accessor's declaration in units that actually use it.
#define WVRT_CSTR_VECTOR_LOAD(paths, index, file, start, end) \
	__extension__ ({ \
		extern wvrt_slice wvrt_c_string_vector_load(wvrt_slice, uint32_t, int32_t, uint32_t, uint32_t); \
		wvrt_c_string_vector_load((paths), (index), (file), (start), (end)); \
	})

// A successful native replacement consumes the old handle even if the pointer value is unchanged.
#define WVRT_REPLACE_HANDLE(slot, present) do { if (present) (slot) = NULL; } while (0)

// Transfer one owning array pointer and leave the original slot empty.
static inline wvrt_array *wvrt_array_take(wvrt_array **wvrt_slot) {
	wvrt_array *wvrt_result = *wvrt_slot;
	*wvrt_slot = NULL;
	return wvrt_result;
}

// Borrow the full owner as a shared view over its existing storage.
static inline wvrt_slice wvrt_array_borrow_shared(const wvrt_array *wvrtbuffer) {
	return (wvrt_slice){wvrtbuffer->wvrt_items, wvrtbuffer->wvrt_length, wvrtbuffer->wvrt_element_size};
}

// Borrow the full owner as a writable view over its existing storage.
static inline wvrt_mut_slice wvrt_array_borrow_mut(wvrt_array *wvrtbuffer) {
	return (wvrt_mut_slice){wvrtbuffer->wvrt_items, wvrtbuffer->wvrt_length, wvrtbuffer->wvrt_element_size};
}

// Reborrow the same byte range with read-only access.
static inline wvrt_slice wvrt_share_mut_slice(wvrt_mut_slice wvrtview) {
	return (wvrt_slice){wvrtview.wvrt_items, wvrtview.wvrt_length, wvrtview.wvrt_element_size};
}

wvrt_array *wvrt_array_new(uint32_t wvrt_length, size_t wvrt_element_size,
	size_t wvrt_element_alignment, wvrt_location wvrt_site);
wvrt_array *wvrt_array_try_new(uint32_t wvrt_length, size_t wvrt_size, size_t wvrt_alignment);
wvrt_array *wvrt_array_new_at_span(uint32_t wvrt_length, size_t wvrt_element_size, size_t wvrt_element_alignment,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_array *wvrt_array_new_u8_at_span(uint32_t wvrt_length, int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_array *wvrt_array_new_rows_at_span(uint32_t wvrt_length, int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_slice wvrt_array_borrow_row_at_span(wvrt_slice wvrt_rows, uint32_t wvrt_index,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_array *wvrt_array_row_owner_at_span(wvrt_array *rows, uint32_t index,
	int32_t file, uint32_t start, uint32_t end);
void wvrt_array_store_row_at_span(wvrt_mut_slice wvrt_rows, uint32_t wvrt_index, wvrt_array *wvrt_row,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_array *wvrt_array_try_new_owned(uint32_t length, size_t size, size_t alignment,
	void (*drop)(void *));
wvrt_array *wvrt_array_new_owned_at_span(uint32_t length, size_t size, size_t alignment,
	void (*drop)(void *), int32_t file, uint32_t start, uint32_t end);
const void *wvrt_array_borrow_owned_at_span(wvrt_slice view, uint32_t index,
	int32_t file, uint32_t start, uint32_t end);
void *wvrt_array_borrow_mut_owned_at_span(wvrt_mut_slice view, uint32_t index,
	int32_t file, uint32_t start, uint32_t end);
void wvrt_array_store_owned_at_span(wvrt_mut_slice view, uint32_t index, void *slot,
	void (*drop)(void *), int32_t file, uint32_t start, uint32_t end);
void wvrt_array_replace_owned_at_span(wvrt_mut_slice view, uint32_t index, void *incoming,
	void *previous, void (*drop)(void *), int32_t file, uint32_t start, uint32_t end);
void wvrt_array_replace_value_at_span(wvrt_mut_slice view, uint32_t index, const void *incoming,
	void *previous, int32_t file, uint32_t start, uint32_t end);
wvrt_array *wvrt_array_replace_row_at_span(wvrt_mut_slice view, uint32_t index, wvrt_array *incoming,
	int32_t file, uint32_t start, uint32_t end);
void wvrt_array_push_owned_at_span(wvrt_array *owner, void *slot, int32_t file, uint32_t start, uint32_t end);
void wvrt_array_remove_owned_at_span(wvrt_array *owner, uint32_t index, void *slot,
	int32_t file, uint32_t start, uint32_t end);

// Declare the same owning slot in each unit without giving its callback multiple identities.
#define WVRT_DECLARE_OWNED_SLOT(type, slot) \
	typedef struct { bool wvrt_live; type wvrt_value; } slot

// Define the recursive callback using an already-declared exact slot layout.
#define WVRT_DEFINE_OWNED_SLOT_BODY(type, slot, drop, destroy, linkage) \
	linkage void drop(void *wvrt_item) { \
		slot *wvrt_slot = wvrt_item; \
		/* The record storage belongs to the slot only while populated. */ \
		if (wvrt_slot->wvrt_live) { \
			destroy(&wvrt_slot->wvrt_value); \
			wvrt_slot->wvrt_live = false; \
		} \
	}

// Retain the combined declaration and callback interface for existing emitters.
#define WVRT_DEFINE_OWNED_SLOT_LINKAGE(type, slot, drop, destroy, linkage) \
	WVRT_DECLARE_OWNED_SLOT(type, slot); \
	WVRT_DEFINE_OWNED_SLOT_BODY(type, slot, drop, destroy, linkage)

// Wrap an owning aggregate in a private slot for the ordinary one-unit emitter.
#define WVRT_DEFINE_OWNED_SLOT(type, slot, drop, destroy) \
	WVRT_DEFINE_OWNED_SLOT_LINKAGE(type, slot, drop, destroy, static inline __attribute__((unused)))

// Define the callback once in the original context while other units declare its address.
#define WVRT_DEFINE_LINKED_OWNED_SLOT(type, slot, drop, destroy) \
	WVRT_DEFINE_OWNED_SLOT_LINKAGE(type, slot, drop, destroy, )

// Define one external callback after a shared header has declared its slot and address.
#define WVRT_DEFINE_LINKED_OWNED_SLOT_BODY(type, slot, drop, destroy) \
	WVRT_DEFINE_OWNED_SLOT_BODY(type, slot, drop, destroy, )

// Declare initialized nonowning values with the existing occupied-slot codec.
#define WVRT_DECLARE_VALUE_SLOT(type, slot) WVRT_DECLARE_OWNED_SLOT(type, slot)

// Clear occupancy without reading or destroying any borrowed payload fields.
#define WVRT_DEFINE_VALUE_SLOT_BODY(type, slot, drop, linkage) \
	linkage void drop(void *wvrt_item) { \
		slot *wvrt_slot = wvrt_item; \
		wvrt_slot->wvrt_live = false; \
	}

// Share one layout between the local and externally linked callback forms.
#define WVRT_DEFINE_VALUE_SLOT_LINKAGE(type, slot, drop, linkage) \
	WVRT_DECLARE_VALUE_SLOT(type, slot); \
	WVRT_DEFINE_VALUE_SLOT_BODY(type, slot, drop, linkage)

// Keep a private callback for ordinary one-unit output.
#define WVRT_DEFINE_VALUE_SLOT(type, slot, drop) \
	WVRT_DEFINE_VALUE_SLOT_LINKAGE(type, slot, drop, static inline __attribute__((unused)))

// Define the callback once when separate native units share its address.
#define WVRT_DEFINE_LINKED_VALUE_SLOT(type, slot, drop) \
	WVRT_DEFINE_VALUE_SLOT_LINKAGE(type, slot, drop, )

// Retain the same shared-header/body split as existing occupied owner slots.
#define WVRT_DEFINE_LINKED_VALUE_SLOT_BODY(type, slot, drop) \
	WVRT_DEFINE_VALUE_SLOT_BODY(type, slot, drop, )

// Install the same occupied-slot cleanup on a successful fallible allocation.
#define wvrt_owned_array_try_new(slot, drop, count) \
	wvrt_array_try_new_owned((count), sizeof(slot), _Alignof(slot), (drop))

// Use the slot layout and its exact destructor for the owning descriptor.
#define wvrt_owned_array_new(slot, drop, count, file, start, end) \
	wvrt_array_new_owned_at_span((count), sizeof(slot), _Alignof(slot), (drop), (file), (start), (end))

// Lend the inline record only after checking its slot.
#define wvrt_owned_array_borrow(slot, view, index, file, start, end) \
	(&((const slot *)wvrt_array_borrow_owned_at_span((view), (index), (file), (start), (end)))->wvrt_value)
#define wvrt_owned_array_borrow_mut(slot, view, index, file, start, end) \
	(&((slot *)wvrt_array_borrow_mut_owned_at_span((view), (index), (file), (start), (end)))->wvrt_value)

// Take the live value while retaining an empty slot at the same array index.
#define wvrt_owned_array_take(slot, view, index, file, start, end) \
	__extension__ ({ \
		slot *wvrt_taken = wvrt_array_borrow_mut_owned_at_span((view), (index), (file), (start), (end)); \
		wvrt_taken->wvrt_live = false; \
		wvrt_taken->wvrt_value; \
	})

// Pass the captured owner through a populated slot of the same layout.
#define wvrt_owned_array_store(slot, drop, view, index, value, file, start, end) \
	wvrt_array_store_owned_at_span((view), (index), &(slot){true, (value)}, (drop), (file), (start), (end))

// Exchange two live owners without invoking the old value's destructor.
#define wvrt_owned_array_replace(slot, drop, view, index, value, file, start, end) \
	__extension__ ({ \
		slot wvrt_incoming = {true, (value)}; \
		slot wvrt_previous; \
		wvrt_array_replace_owned_at_span((view), (index), &wvrt_incoming, &wvrt_previous, \
			(drop), (file), (start), (end)); \
		wvrt_previous.wvrt_value; \
	})

// Capture an exact copyable value and return the previous value at the same index.
#define wvrt_array_replace_value(type, view, index, value, file, start, end) \
	__extension__ ({ \
		type wvrt_incoming = (value); \
		type wvrt_previous; \
		wvrt_array_replace_value_at_span((view), (index), &wvrt_incoming, &wvrt_previous, \
			(file), (start), (end)); \
		wvrt_previous; \
	})
#define wvrt_owned_array_push(slot, owner, value, file, start, end) \
	wvrt_array_push_owned_at_span((owner), &(slot){true, (value)}, (file), (start), (end))

// Keep the captured record available to the rejection variant if growth fails.
#define wvrt_owned_array_try_push(slot, owner, value) \
	wvrt_array_try_push((owner), &(slot){true, (value)})

// Transfer the removed record, with the slot's live flag consumed by the removal.
#define wvrt_owned_array_remove(slot, owner, index, file, start, end) \
	__extension__ ({ \
		slot wvrt_removed; \
		wvrt_array_remove_owned_at_span((owner), (index), &wvrt_removed, (file), (start), (end)); \
		wvrt_removed.wvrt_value; \
	})

// Measure whole integer elements once and retain the original mutable pointer only for an owner.
wvrt_array *wvrt_snapshot_elements_at_span(const void *source, uint32_t length, uint32_t limit,
	size_t size, size_t alignment, void *owner, void (*release)(void *),
	int32_t file, uint32_t start, uint32_t end);
#define WVRT_COPY_TERMINATED(type, pointer, file, start, end) \
	WVRT_COPY_ELEMENTS(type, pointer, NULL, NULL, file, start, end)
#define WVRT_COPY_OWNED_TERMINATED(type, pointer, release, file, start, end) \
	WVRT_COPY_ELEMENTS(type, pointer, wvrt_text, release, file, start, end)
#define WVRT_COPY_ELEMENTS(type, pointer, owner, release, file, start, end) \
	__extension__ ({ \
		__typeof__(pointer) wvrt_text = (pointer); \
		wvrt_array *wvrt_copy = NULL; \
		/* Preserve native absence independently of a present zero-length result. */ \
		if (wvrt_text != NULL) { \
			/* Defer failure until the release callback has run even at the representable limit. */ \
			const size_t wvrt_max = SIZE_MAX / sizeof(type); \
			const uint32_t wvrt_limit = wvrt_max < UINT32_MAX ? (uint32_t)wvrt_max : UINT32_MAX; \
			const uint32_t wvrt_length = WVRT_C_ZERO_ELEMENTS(type, wvrt_text, wvrt_limit); \
			wvrt_copy = wvrt_snapshot_elements_at_span(wvrt_text, wvrt_length, wvrt_limit, \
				sizeof(type), _Alignof(type), (owner), (release), (file), (start), (end)); \
		} \
		wvrt_copy; \
	})

wvrt_array *wvrt_snapshot_slot_cstr_at_span(const void *slot,
	int32_t file, uint32_t start, uint32_t end);
wvrt_array *wvrt_snapshot_borrowed_cstr_at_span(const char *wvrt_text,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_array *wvrt_snapshot_bytes_at_span(const char *wvrt_source, const uint8_t *wvrt_terminators,
	size_t wvrt_count, size_t wvrt_bound, bool wvrt_bounded,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_array *wvrt_snapshot_record_cstr_at_span(const char *wvrt_text, bool wvrt_required,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_array *wvrt_snapshot_destination_cstr_at_span(const char *text, wvrt_slice view,
	int32_t file, uint32_t start, uint32_t end);
wvrt_array *wvrt_snapshot_bounded_cstr_at_span(const char *wvrt_text, size_t wvrt_capacity,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

wvrt_array *wvrt_snapshot_extended_cstr_at_span(const void *record, uintmax_t extent,
	size_t field_offset, size_t extent_end, int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

// Capture the record pointer once and use the native header's complete field type and size.
#define WVRT_SNAPSHOT_CSTR_FIELD_AT_SPAN(result, field, file, start, end) \
	__extension__ ({ \
		__auto_type wvrt_record = (result); \
		wvrt_record == NULL ? NULL : wvrt_snapshot_bounded_cstr_at_span( \
			wvrt_record->field, sizeof(wvrt_record->field), (file), (start), (end)); \
	})

// Copy from the declared native byte extent rather than the field's nominal array bound.
#define WVRT_SNAPSHOT_EXTENDED_CSTR_FIELD_AT_SPAN(result, field, extent, file, start, end) \
	__extension__ ({ \
		__auto_type wvrt_record = (result); \
		wvrt_record == NULL ? NULL : wvrt_snapshot_extended_cstr_at_span( \
			wvrt_record, (uintmax_t)WVRT_INTEGER_EXTENT(wvrt_record->extent), offsetof(__typeof__(*wvrt_record), field), \
			offsetof(__typeof__(*wvrt_record), extent) + sizeof(wvrt_record->extent), \
			(file), (start), (end)); \
	})

wvrt_array *wvrt_snapshot_exact_cstr_at_span(const void *record, uintmax_t extent,
	uintmax_t length, size_t field_offset, size_t extent_end, size_t length_end,
	int32_t file, uint32_t start, uint32_t end);

// A short allocation guarantees the text through length plus its terminator, even when extent includes padding.
#define WVRT_SNAPSHOT_EXACT_CSTR_FIELD_AT_SPAN(result, field, extent, length, file, start, end) \
	__extension__ ({ \
		__auto_type wvrt_record = (result); \
		wvrt_record == NULL ? NULL : wvrt_snapshot_exact_cstr_at_span( \
			wvrt_record, (uintmax_t)WVRT_INTEGER_EXTENT(wvrt_record->extent), \
			(uintmax_t)WVRT_INTEGER_EXTENT(wvrt_record->length), offsetof(__typeof__(*wvrt_record), field), \
			offsetof(__typeof__(*wvrt_record), extent) + sizeof(wvrt_record->extent), \
			offsetof(__typeof__(*wvrt_record), length) + sizeof(wvrt_record->length), \
			(file), (start), (end)); \
	})

wvrt_array *wvrt_snapshot_cstr_at_span(char *wvrt_text, void (*wvrt_release)(void *),
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_array *wvrt_snapshot_chars_at_span(char *wvrt_text, void (*wvrt_release)(char *),
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_array *wvrt_snapshot_packed_cstrs_at_span(const char *source, uint32_t count, uint32_t bound,
	bool bounded, int32_t file, uint32_t start, uint32_t end);

wvrt_array *wvrt_snapshot_cstrs_at_span(char *const *wvrt_table,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_array *wvrt_require_array_at_span(wvrt_array *wvrt_value, int32_t wvrt_file,
	uint32_t wvrt_start, uint32_t wvrt_end);
const void *wvrt_require_borrow_at_span(const void *wvrt_value, int32_t wvrt_file,
	uint32_t wvrt_start, uint32_t wvrt_end);
// Check already-computed optional presence without accepting or narrowing its payload.
void wvrt_optional_require_present_at_span(bool present, int32_t file, uint32_t start, uint32_t end);
void wvrt_array_drop(wvrt_array *wvrt_buffer);
wvrt_array *wvrt_array_retain(wvrt_array *owner);
// Only a scoped range carries a monotone cursor beside its shared lifetime.
typedef struct {
	wvrt_array owner;
	_Atomic uint32_t next;
} wvrt_range_loan;
bool wvrt_range_claim(wvrt_range_loan *range, uint32_t *index);
void wvrt_array_wait_unique(const wvrt_array *owner);
void wvrt_array_release(wvrt_array *owner);

// Clone only the descriptor of a checked single-field shared record.
#define wvrt_record_clone(type, source, field) ((type){.field = wvrt_array_retain((source)->field)})

// Supply typed, expression-local storage for the displaced value and optional result.
void *wvrt_record_exchange(void *place, void *incoming, size_t size);
void *wvrt_record_take(void *place, void *result, size_t present, size_t payload,
		const size_t *fields, size_t count);
#define wvrt_record_replace(type, place, incoming) \
	(*(type *)wvrt_record_exchange((place), (type[]){(incoming)}, sizeof(type)))
#define wvrt_record_try_take(option, place, ...) \
	(*(option *)wvrt_record_take((place), &(option){0}, offsetof(option, wvrt_present), \
		offsetof(option, wvrt_value), (const size_t[]){__VA_ARGS__}, \
		sizeof((const size_t[]){__VA_ARGS__}) / sizeof(size_t)))

// An exchange adapter owns the concrete type, invocation and cleanup of a retained value.
typedef enum {
	WVRT_EXCHANGE_PREPARE,
	WVRT_EXCHANGE_SWAP,
	WVRT_EXCHANGE_INVOKE,
	WVRT_EXCHANGE_DROP
} wvrt_exchange_action;
typedef struct wvrt_exchange wvrt_exchange;
typedef bool (*wvrt_exchange_adapter)(wvrt_exchange *, void *, wvrt_exchange_action);
struct wvrt_exchange {
	void *storage;
	wvrt_exchange_adapter adapter;
	uint32_t identity;
};

// Allocate empty arrays with the original element layout before changing any caller storage.
bool wvrt_exchange_prepare(wvrt_exchange *owner, const void *source, size_t size,
	const size_t *fields, size_t count);

// Release all direct array fields and invalidate the retained storage.
void wvrt_exchange_drop(wvrt_exchange *owner, const size_t *fields, size_t count);

void wvrt_inline_slot_require(bool live, int32_t file, uint32_t start, uint32_t end);

// Point at a populated inline element while preserving the pointer's access mode.
#define WVRT_INLINE_SLOT_ADDRESS(slot, file, start, end) \
	__extension__ ({ \
		__auto_type wvrt_slot = (slot); \
		wvrt_inline_slot_require(wvrt_slot->wvrt_live, (file), (start), (end)); \
		&wvrt_slot->wvrt_value; \
	})

// Move out of a live slot while keeping its containing array available.
#define WVRT_INLINE_SLOT_TAKE(slot, file, start, end) \
	__extension__ ({ \
		__auto_type wvrt_slot = (slot); \
		wvrt_inline_slot_require(wvrt_slot->wvrt_live, (file), (start), (end)); \
		wvrt_slot->wvrt_live = false; \
		wvrt_slot->wvrt_value; \
	})

// Drop the heap owner stored in an initialized inline slot.
static inline void wvrt_inline_array_slot_drop(wvrt_array **slot) {
	wvrt_array_drop(*slot);
}

// A replacement retires the prior owner and also fills a slot left by a move.
#define WVRT_INLINE_SLOT_REPLACE(slot, replacement, destroy) \
	__extension__ ({ \
		__auto_type wvrt_slot = (slot); \
		if (wvrt_slot->wvrt_live) { destroy(&wvrt_slot->wvrt_value); } \
		wvrt_slot->wvrt_value = (replacement); \
		wvrt_slot->wvrt_live = true; \
	})

// Exchange a copyable inline element after its existing checked-index expression.
#define WVRT_INLINE_VALUE_EXCHANGE(place, replacement) \
	__extension__ ({ \
		__auto_type wvrt_place = (place); \
		__auto_type wvrt_previous = *wvrt_place; \
		*wvrt_place = (replacement); \
		wvrt_previous; \
	})

// Keep inline slots initialized and release the captured input before a bounds or vacancy trap.
#define WVRT_INLINE_ARRAY_EXCHANGE(array, count, index, replacement, destroy, file, start, end) \
	__extension__ ({ \
		__auto_type wvrt_array_place = (array); \
		uint32_t wvrt_index = (index); \
		__auto_type wvrt_incoming = (replacement); \
		if (wvrt_index >= (count)) { destroy(&wvrt_incoming); } \
		size_t wvrt_checked = wvrt_array_index_at_span((count), wvrt_index, (file), (start), (end)); \
		__auto_type wvrt_slot = &wvrt_array_place->wvrt_items[wvrt_checked]; \
		if (!wvrt_slot->wvrt_live) { destroy(&wvrt_incoming); } \
		wvrt_inline_slot_require(wvrt_slot->wvrt_live, (file), (start), (end)); \
		__auto_type wvrt_previous = wvrt_slot->wvrt_value; \
		wvrt_slot->wvrt_value = wvrt_incoming; \
		wvrt_previous; \
	})

bool wvrt_array_try_reserve(wvrt_array *wvrt_buffer, uint32_t wvrt_capacity);
bool wvrt_slice_try_copy(wvrt_mut_slice wvrt_destination, wvrt_slice wvrt_source);
bool wvrt_array_try_extend(wvrt_array *wvrt_buffer, wvrt_slice wvrt_source);
bool wvrt_array_try_push(wvrt_array *wvrt_buffer, const void *wvrt_value);
void wvrt_array_reserve_at_span(wvrt_array *wvrt_buffer, uint32_t wvrt_capacity,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
void wvrt_array_push_at_span(wvrt_array *wvrt_buffer, const void *wvrt_value,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
void wvrt_array_remove_at_span(wvrt_array *wvrt_buffer, uint32_t wvrt_index, void *wvrt_result,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_array *wvrt_array_remove_row_at_span(wvrt_array *wvrt_buffer, uint32_t wvrt_index,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
wvrt_array *wvrt_array_take_row_at_span(wvrt_array *wvrt_buffer, uint32_t wvrt_index,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
void wvrt_array_truncate_at_span(wvrt_array *wvrt_buffer, uint32_t wvrt_length,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

// Return the removed value with its exact element type, including aggregate types.
#define wvrt_array_remove_value(type, owner, index, file, start, end) \
	__extension__ ({ \
		type wvrt_removed; \
		wvrt_array_remove_at_span((owner), (index), &wvrt_removed, (file), (start), (end)); \
		wvrt_removed; \
	})
// Construct an inclusive original byte boundary without dereferencing it or doing arithmetic on null.
const void *wvrt_native_byte_cursor(wvrt_slice source, uint32_t index,
	int32_t file, uint32_t start, uint32_t end);
// Construct a readonly original element boundary after checking stride, alignment and extent.
const void *wvrt_native_array_cursor(wvrt_slice source, uint32_t index, size_t width, size_t alignment,
	int32_t file, uint32_t start, uint32_t end);
// Reject negative and excessive native counts before subtracting the original checked offset.
uint32_t wvrt_native_span(uintmax_t count, uint32_t length, uint32_t offset,
	int32_t file, uint32_t start, uint32_t end);
// Preserve writable byte storage only for a separately checked mutable source acquisition.
void *wvrt_native_mut_byte_cursor(wvrt_mut_slice source, uint32_t index,
	int32_t file, uint32_t start, uint32_t end);

// Require a terminator in the initialized suffix before lending its first byte.
void *wvrt_native_terminated_cursor(wvrt_mut_slice source, uint32_t index,
	int32_t file, uint32_t start, uint32_t end);

// Require one complete aligned native-sized window in initialized byte storage.
void *wvrt_native_aligned_buffer(wvrt_mut_slice source, uint32_t index, size_t width, size_t alignment,
	int32_t file, uint32_t start, uint32_t end);

wvrt_slice wvrt_slice_range_u8(const void *wvrt_items, uint32_t wvrt_length,
	uint32_t wvrt_start, uint32_t wvrt_end, wvrt_location wvrt_site);
// Presence distinguishes an absent request from a successfully narrowed empty view.
wvrt_optional_slice wvrt_slice_try_exact(wvrt_slice view, uint32_t offset, uint32_t extent);
wvrt_slice wvrt_slice_require_present_at_span(wvrt_optional_slice option, int32_t file, uint32_t start, uint32_t end);
wvrt_slice wvrt_slice_range_at_span(wvrt_slice wvrt_view, uint32_t wvrt_start, uint32_t wvrt_end,
	int32_t wvrt_file, uint32_t wvrt_span_start, uint32_t wvrt_span_end);
wvrt_slice wvrt_slice_range_u8_at_span(wvrt_slice wvrt_view, uint32_t wvrt_start, uint32_t wvrt_end,
	int32_t wvrt_file, uint32_t wvrt_span_start, uint32_t wvrt_span_end);
wvrt_mut_slice wvrt_mut_slice_range_u8(void *wvrt_items, uint32_t wvrt_length,
	uint32_t wvrt_start, uint32_t wvrt_end, wvrt_location wvrt_site);
wvrt_mut_slice wvrt_mut_slice_range_at_span(wvrt_mut_slice wvrt_view, uint32_t wvrt_start, uint32_t wvrt_end,
	int32_t wvrt_file, uint32_t wvrt_span_start, uint32_t wvrt_span_end);
wvrt_mut_slice wvrt_mut_slice_range_u8_at_span(wvrt_mut_slice wvrt_view, uint32_t wvrt_start, uint32_t wvrt_end,
	int32_t wvrt_file, uint32_t wvrt_span_start, uint32_t wvrt_span_end);
void wvrt_check_slice_extent_at_span(uint32_t wvrt_length, uint32_t wvrt_expected,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
size_t wvrt_slice_offset(uint32_t wvrt_length, uint32_t wvrt_index, wvrt_location wvrt_site);
// Access native callback bytes using only original arguments or captured temporaries.
#define WVRT_CALLBACK_PREFIX uintmax_t wvrt_callback_prefix = 0
#define WVRT_CALLBACK_POSITIVE(n) ((n) > 0 ? (uintmax_t)(n) : 0)
#define WVRT_CALLBACK_STRING(p,n,i,f,s,e) \
	wvrt_callback_string((p), WVRT_CALLBACK_POSITIVE(n), (i), (f), (s), (e))
#define WVRT_CALLBACK_LOAD(p,n,i,f,s,e) \
	wvrt_callback_load((p), WVRT_CALLBACK_POSITIVE(n), (i), (f), (s), (e))
#define WVRT_CALLBACK_STORE(p,n,i,b,f,s,e) \
	wvrt_callback_store((p), WVRT_CALLBACK_POSITIVE(n), (i), (b), &wvrt_callback_prefix, (f), (s), (e))
#define WVRT_CALLBACK_REPORT(n,f,s,e) \
	wvrt_callback_report(WVRT_CALLBACK_POSITIVE(n), wvrt_callback_prefix, (f), (s), (e))

wvrt_array *wvrt_callback_string(const char *const *, uintmax_t, uint32_t, int32_t, uint32_t, uint32_t);
uint8_t wvrt_callback_load(const void *, uintmax_t, uint32_t, int32_t, uint32_t, uint32_t);
void wvrt_callback_store(void *, uintmax_t, uint32_t, uint8_t, uintmax_t *, int32_t, uint32_t, uint32_t);
void wvrt_callback_report(uintmax_t, uintmax_t, int32_t, uint32_t, uint32_t);

size_t wvrt_slice_offset_at_span(uint32_t wvrt_length, uint32_t wvrt_index,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
size_t wvrt_array_index_at_span(uint32_t wvrt_length, uint32_t wvrt_index,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
// Keep inline element resolution inside the adapter with the original checked view.
static inline void *wvrt_indexed_element(wvrt_mut_slice view, uint32_t index,
		int32_t file, uint32_t start, uint32_t end) {
	size_t position = wvrt_array_index_at_span(view.wvrt_length, index, file, start, end);
	return (unsigned char *)view.wvrt_items + position * view.wvrt_element_size;
}

uint8_t wvrt_slice_load_u8(const void *wvrt_items, uint32_t wvrt_length, uint32_t wvrt_index,
	wvrt_location wvrt_site);
uint8_t wvrt_slice_load_u8_at_span(wvrt_slice wvrt_view, uint32_t wvrt_index,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
void wvrt_slice_store_u8(void *wvrt_items, uint32_t wvrt_length, uint32_t wvrt_index,
	uint8_t wvrt_value, wvrt_location wvrt_site);
void wvrt_slice_store_u8_at_span(wvrt_mut_slice wvrt_view, uint32_t wvrt_index, uint8_t wvrt_value,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
int64_t wvrt_int_convert(int64_t wvrt_value, int64_t wvrt_min, int64_t wvrt_max,
	wvrt_location wvrt_site);
_Noreturn void wvrt_int_conversion_trap(int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
_Noreturn void wvrt_float_conversion_trap(int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

// Compare the original floating value before the generated cast truncates it.
#define wvrt_check_float_to_wide_int(value, lower, upper, is_signed, file, start, end) \
	__extension__ ({ \
		__typeof__(value) wvrt_input = (value); \
		/* Signed limits include the minimum. Unsigned inputs must exceed -1. */ \
		if (!(((is_signed) ? wvrt_input >= (lower) : wvrt_input > (lower)) && wvrt_input < (upper))) { \
			wvrt_int_conversion_trap((file), (start), (end)); \
		} \
		wvrt_input; \
	})

// Test the finite limit in the original integer type before rounding to float.
#define wvrt_check_wide_int_to_float(value, limit, is_signed, file, start, end) \
	__extension__ ({ \
		__typeof__(value) wvrt_input = (value); \
		const __typeof__(value) wvrt_limit = (__typeof__(value))(limit); \
		/* Unsigned words have no negative bound. */ \
		if (wvrt_input > wvrt_limit || ((is_signed) && wvrt_input < -wvrt_limit)) { \
			wvrt_float_conversion_trap((file), (start), (end)); \
		} \
		wvrt_input; \
	})
uint64_t wvrt_int_from_bytes(wvrt_slice wvrt_view, int32_t wvrt_width, bool wvrt_big_endian,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
int64_t wvrt_signed_from_bytes(wvrt_slice wvrt_view, int32_t wvrt_width, bool wvrt_big_endian,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

const uint8_t *wvrt_integer_bytes(wvrt_slice wvrt_view, int32_t wvrt_width, bool wvrt_valid,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

#ifdef WVRT_HAS_INT256
// Check the view, then assemble its full unsigned representation in the requested order.
static inline wvrt_u256 wvrt_u256_from_bytes(wvrt_slice wvrt_view, int32_t wvrt_width, bool wvrt_big_endian,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	const uint8_t *wvrt_bytes = wvrt_integer_bytes(wvrt_view, wvrt_width, wvrt_width == 32,
		wvrt_file, wvrt_start, wvrt_end);
	wvrt_u256 wvrt_bits = 0;
	// Read unaligned bytes from the most significant end of the encoding.
	for (int32_t wvrt_index = 0; wvrt_index < wvrt_width; ++wvrt_index) {
		int32_t wvrt_offset = wvrt_big_endian ? wvrt_index : wvrt_width - 1 - wvrt_index;
		wvrt_bits = (wvrt_bits << 8) | wvrt_bytes[wvrt_offset];
	}
	return wvrt_bits;
}

// Interpret all 256 bits using only representable signed casts, including the minimum.
static inline wvrt_i256 wvrt_i256_from_wrapped_bits(wvrt_u256 wvrt_bits) {
	if (wvrt_bits <= ((wvrt_u256)-1 >> 1)) { return (wvrt_i256)wvrt_bits; }
	return -1 - (wvrt_i256)(~wvrt_bits);
}

// Decode a signed value using the same bit interpretation as wrapping arithmetic.
static inline wvrt_i256 wvrt_i256_from_bytes(wvrt_slice wvrt_view, int32_t wvrt_width, bool wvrt_big_endian,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	return wvrt_i256_from_wrapped_bits(
		wvrt_u256_from_bytes(wvrt_view, wvrt_width, wvrt_big_endian, wvrt_file, wvrt_start, wvrt_end));
}
#endif

// Use the target compiler's integer range, including aliases wider than int64_t.
#define wvrt_int_to_native(type, value, file, start, end) \
	__extension__ ({ \
		/* Overflow builtins cannot store a boolean. Check the 0..1 range explicitly. */ \
		__typeof__(_Generic((type)0, _Bool: (unsigned char)0, default: (type)0)) wvrt_result; \
		/* Addition of zero checks representability without first narrowing the value. */ \
		if (__builtin_add_overflow((value), 0, &wvrt_result) || \
			_Generic((type)0, _Bool: wvrt_result > 1, default: false)) { \
			wvrt_int_conversion_trap((file), (start), (end)); \
		} \
		(type)wvrt_result; \
	})

// Test representability without narrowing the input or touching caller storage.
#define wvrt_int_fits_type(type, value) (!__builtin_add_overflow((value), 0, &(type){0}))

_Noreturn void wvrt_int_arithmetic_trap(int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

// The overflow builtin supplies the modulo result in the exact destination type.
#define wvrt_int_wrapping(check, type, left, right) \
	__extension__ ({ \
		type wvrt_result; \
		(void)check((left), (right), &wvrt_result); \
		wvrt_result; \
	})

// A checked result uses the same exact-width builtin and reports overflow at the head.
#define wvrt_int_checked(check, type, left, right, file, start, end) \
	__extension__ ({ \
		type wvrt_result; \
		/* Test representability before exposing the result. */ \
		if (check((left), (right), &wvrt_result)) { \
			wvrt_int_arithmetic_trap((file), (start), (end)); \
		} \
		wvrt_result; \
	})

// Let the compiler check the exact pointee width and publish only a valid result.
#define wvrt_int_try_overflow(check, left, right, output) \
	__extension__ ({ \
		__typeof__(*(output)) wvrt_left = (left); \
		__typeof__(*(output)) wvrt_right = (right); \
		__typeof__(*(output)) *wvrt_output = (output); \
		__typeof__(*wvrt_output) wvrt_value; \
		bool wvrt_ok = !check(wvrt_left, wvrt_right, &wvrt_value); \
		/* An overflow builtin may write a truncated result on failure. */ \
		if (wvrt_ok) { \
			*wvrt_output = wvrt_value; \
		} \
		wvrt_ok; \
	})

#ifdef WVRT_HAS_INT256
// Multiply modulo 2^256 before interpreting the signed result.
static inline wvrt_i256 wvrt_i256_wrapping_mul(wvrt_i256 wvrt_left, wvrt_i256 wvrt_right) {
	return wvrt_i256_from_wrapped_bits((wvrt_u256)wvrt_left * (wvrt_u256)wvrt_right);
}

// Unsigned C multiplication already returns the modulo product.
static inline wvrt_u256 wvrt_u256_wrapping_mul(wvrt_u256 wvrt_left, wvrt_u256 wvrt_right) {
	return wvrt_left * wvrt_right;
}

// Select the exact result type of the captured operands.
#define wvrt_int256_wrapping_mul(type, left, right) \
	_Generic((type)0, wvrt_i256: wvrt_i256_wrapping_mul, wvrt_u256: wvrt_u256_wrapping_mul)((left), (right))

// Clang does not provide signed mul-overflow at this width. Check magnitudes first.
static inline bool wvrt_i256_mul_overflow(wvrt_i256 wvrt_left, wvrt_i256 wvrt_right, wvrt_i256 *wvrt_result) {
	const bool wvrt_negative = (wvrt_left < 0) != (wvrt_right < 0);
	const wvrt_u256 wvrt_a = wvrt_left < 0 ? (wvrt_u256)0 - (wvrt_u256)wvrt_left : (wvrt_u256)wvrt_left;
	const wvrt_u256 wvrt_b = wvrt_right < 0 ? (wvrt_u256)0 - (wvrt_u256)wvrt_right : (wvrt_u256)wvrt_right;
	const wvrt_u256 wvrt_sign = (wvrt_u256)1 << 255;
	const wvrt_u256 wvrt_limit = wvrt_negative ? wvrt_sign : wvrt_sign - 1;
	// Divide only by a nonzero magnitude and keep the output unchanged on overflow.
	if (wvrt_b != 0 && wvrt_a > wvrt_limit / wvrt_b) { return true; }
	const wvrt_u256 wvrt_product = wvrt_a * wvrt_b;
	*wvrt_result = wvrt_i256_from_wrapped_bits(wvrt_negative ? (wvrt_u256)0 - wvrt_product : wvrt_product);
	return false;
}

// Check the unsigned limit before storing a fitting product.
static inline bool wvrt_u256_mul_overflow(wvrt_u256 wvrt_left, wvrt_u256 wvrt_right, wvrt_u256 *wvrt_result) {
	if (wvrt_right != 0 && wvrt_left > (wvrt_u256)-1 / wvrt_right) { return true; }
	*wvrt_result = wvrt_left * wvrt_right;
	return false;
}

// Match the shared overflow helper contract, using the exact output pointee type.
#define wvrt_int256_mul_overflow(left, right, output) \
	_Generic((output), wvrt_i256 *: wvrt_i256_mul_overflow, wvrt_u256 *: wvrt_u256_mul_overflow)((left), (right), (output))

#define WVRT_INT256_SIGNED_MIN wvrt_i256: (-1 - (wvrt_i256)((wvrt_u256)-1 >> 1)),
#else
#define WVRT_INT256_SIGNED_MIN
#endif

// Include the signed 128-bit minimum only when the target defines the native type.
#ifdef WVRT_HAS_INT128
#define WVRT_WIDE_SIGNED_MIN wvrt_i128: WVRT_I128_NEG_C(0x8000000000000000ULL, 0),
#else
#define WVRT_WIDE_SIGNED_MIN
#endif

// Return the selected signed minimum, or zero for an unsigned integer.
// Narrow minima keep one promoted-int spelling with hosted or resource headers.
#define wvrt_int_signed_min(value) \
	_Generic((value), int8_t: (-127 - 1), int16_t: (-32767 - 1), \
		int32_t: INT32_MIN, int64_t: INT64_MIN, WVRT_WIDE_SIGNED_MIN WVRT_INT256_SIGNED_MIN default: 0)

// Avoid undefined signed arithmetic and leave the destination alone on failure.
#define wvrt_int_try_divide(left, right, output, remainder) \
	__extension__ ({ \
		__typeof__(*(output)) wvrt_left = (left); \
		__typeof__(*(output)) wvrt_right = (right); \
		__typeof__(*(output)) *wvrt_output = (output); \
		__typeof__(*wvrt_output) wvrt_min = wvrt_int_signed_min(wvrt_left); \
		bool wvrt_remainder = (remainder); \
		bool wvrt_ok = false; \
		/* Check the divisor before either C operator can run. */ \
		if (wvrt_right != 0) { \
			bool wvrt_overflow = wvrt_min != 0 && wvrt_left == wvrt_min && wvrt_right == (__typeof__(wvrt_right))-1; \
			/* The signed minimum remainder is zero without executing the C operation. */ \
			if (!wvrt_overflow || wvrt_remainder) { \
				*wvrt_output = (__typeof__(*wvrt_output))(wvrt_overflow ? 0 : \
					(wvrt_remainder ? wvrt_left % wvrt_right : wvrt_left / wvrt_right)); \
				wvrt_ok = true; \
			} \
		} \
		wvrt_ok; \
	})

_Noreturn void wvrt_int_division_trap(bool wvrt_zero, int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

// Use the recoverable guard and convert a failed result into a source-site trap.
#define wvrt_int_divide_at_span(type, left, right, remainder, file, start, end) \
	__extension__ ({ \
		type wvrt_dividend = (left); \
		type wvrt_divisor = (right); \
		type wvrt_division_result; \
		/* The shared guard leaves the result untouched on zero or quotient overflow. */ \
		if (!wvrt_int_try_divide(wvrt_dividend, wvrt_divisor, &wvrt_division_result, (remainder))) { \
			wvrt_int_division_trap(wvrt_divisor == 0, (file), (start), (end)); \
		} \
		wvrt_division_result; \
	})

uint8_t wvrt_int_to_u8(int64_t wvrt_value, int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
int32_t wvrt_int_to_i32(int64_t wvrt_value, int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
uint32_t wvrt_int_to_u32(int64_t wvrt_value, int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
int32_t wvrt_i32_from_wrapped_bits(uint32_t wvrt_bits);
int64_t wvrt_i64_from_wrapped_bits(uint64_t wvrt_bits);
int64_t wvrt_signed_shift_at_span(int64_t wvrt_value, int32_t wvrt_count, bool wvrt_right,
	int32_t width, int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
int32_t wvrt_i32_shift_at_span(int32_t wvrt_value, int32_t wvrt_count, bool wvrt_right,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
int32_t wvrt_i32_add_wrapping(int32_t wvrt_left, int32_t wvrt_right);
int32_t wvrt_i32_sub_wrapping(int32_t wvrt_left, int32_t wvrt_right);
int32_t wvrt_i32_divide_at_span(int32_t wvrt_left, int32_t wvrt_right, bool wvrt_remainder,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
uint32_t wvrt_u32_add_wrapping(uint32_t wvrt_left, uint32_t wvrt_right);
uint32_t wvrt_u32_sub_wrapping(uint32_t wvrt_left, uint32_t wvrt_right);
uint32_t wvrt_u32_divide(uint32_t wvrt_left, uint32_t wvrt_right, bool wvrt_remainder, wvrt_location wvrt_site);
int32_t wvrt_u32_shift_count(int32_t wvrt_count, wvrt_location wvrt_site);
int32_t wvrt_clz(uint64_t wvrt_value, int32_t wvrt_width);
int32_t wvrt_ctz(uint64_t wvrt_value, int32_t wvrt_width);
int32_t wvrt_popcnt(uint64_t wvrt_value, int32_t wvrt_width);
int32_t wvrt_shift_count_at_span(int32_t wvrt_count, int32_t width,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
int32_t wvrt_u32_shift_count_at_span(int32_t wvrt_count, int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
int32_t wvrt_u64_shift_count_at_span(int32_t wvrt_count, int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
uint64_t wvrt_rotate_at_span(uint64_t wvrt_value, int32_t wvrt_count, bool wvrt_right,
	int32_t width, int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
int64_t wvrt_signed_rotate_at_span(int64_t wvrt_value, int32_t wvrt_count, bool wvrt_right,
	int32_t width, int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);
uint64_t wvrt_u64_rotr_at_span(uint64_t wvrt_value, int32_t wvrt_count,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end);

#endif

// View wrappers may request these declarations after the main runtime header was included.
#if defined(WVRT_C_EXPORT_VIEWS) && !defined(WVRT_C_EXPORT_VIEWS_DECLARED)
#define WVRT_C_EXPORT_VIEWS_DECLARED

// Describe one synchronous C export loan and its validated byte extent.
typedef struct {
	const void *wvrt_items;
	size_t wvrt_count;
	size_t wvrt_width;
	size_t wvrt_alignment;
	uint32_t wvrt_exact_count;
	bool wvrt_has_exact_count;
	bool wvrt_writable;
	size_t wvrt_bytes;
} wvrt_c_export_view;

int32_t wvrt_c_export_validate(wvrt_c_export_view *views, size_t length,
	const void *result, size_t result_width, size_t result_alignment);

#endif
