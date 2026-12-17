// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#define WVRT_C_EXPORT_VIEWS
#include "wove_runtime.h"
#undef WVRT_C_EXPORT_VIEWS

#include <errno.h>
#include <float.h>
#include <math.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Keep the runtime usable on targets whose C library has no POSIX threads.
#if (defined(__unix__) || defined(__APPLE__)) && __has_include(<pthread.h>)
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#define WVRT_POSIX_WORKERS 1
#endif

// Report a runtime failure at the originating Wove location and exit.
static _Noreturn void wvrt_trap(wvrt_location wvrtsite, const char *wvrtmessage) {
	fprintf(stderr, "%s:%d:%d: runtime error: %s\n", wvrtsite.wvrt_file, wvrtsite.wvrt_line, wvrtsite.wvrt_column, wvrtmessage);
	exit(EXIT_FAILURE);
}

// Report a runtime failure at the original byte span of a Stage 2 operation.
static _Noreturn void wvrt_trap_at_span(int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend,
	const char *wvrtmessage) {
	fprintf(stderr, "file %" PRId32 " bytes [%" PRIu32 ",%" PRIu32 "): runtime error: %s\n",
		wvrtfile, wvrtstart, wvrtend, wvrtmessage);
	exit(EXIT_FAILURE);
}

// The native floating ABI uses IEEE binary32 and binary64 storage.
_Static_assert(FLT_RADIX == 2 && FLT_MANT_DIG == 24 && FLT_MAX_EXP == 128 &&
	sizeof(float) == sizeof(uint32_t), "Wove f32 requires native binary32");
_Static_assert(DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024 &&
	sizeof(double) == sizeof(uint64_t), "Wove f64 requires native binary64");

// Reinterpret a word as binary32 without changing its representation.
float wvrt_f32_from_bits(uint32_t wvrtbits) {
	float wvrtvalue;
	memcpy(&wvrtvalue, &wvrtbits, sizeof(wvrtvalue));
	return wvrtvalue;
}

// Copy an f32 sign, exponent, and payload to its exact-width integer.
uint32_t wvrt_f32_to_bits(float wvrtvalue) {
	uint32_t wvrtbits;
	memcpy(&wvrtbits, &wvrtvalue, sizeof(wvrtbits));
	return wvrtbits;
}

// Reinterpret a wide word as binary64 without changing its representation.
double wvrt_f64_from_bits(uint64_t wvrtbits) {
	double wvrtvalue;
	memcpy(&wvrtvalue, &wvrtbits, sizeof(wvrtvalue));
	return wvrtvalue;
}

// Copy an f64 sign, exponent, and payload to its exact-width integer.
uint64_t wvrt_f64_to_bits(double wvrtvalue) {
	uint64_t wvrtbits;
	memcpy(&wvrtbits, &wvrtvalue, sizeof(wvrtbits));
	return wvrtbits;
}

// Check the open interval before the generated integer cast truncates toward zero.
double wvrt_float_to_integer(double wvrtvalue, double wvrtlower, double wvrtupper,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// Negating the ordered comparisons rejects NaN along with either overflow.
	if (!(wvrtvalue > wvrtlower && wvrtvalue < wvrtupper)) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "integer conversion out of range");
	}
	return wvrtvalue;
}

// Keep IEEE nonfinite values and reject finite overflow when rounding to binary32.
float wvrt_f32_narrow(double wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// Subnormals and ordinary rounding are part of the destination's native behavior.
	if (isfinite(wvrtvalue) && (wvrtvalue < -FLT_MAX || wvrtvalue > FLT_MAX)) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "floating conversion out of range");
	}
	return (float)wvrtvalue;
}

// Targets without native half support omit the binary16 ABI.
#ifdef WVRT_HAS_F16
_Static_assert(__FLT16_MAX_EXP__ == 16 && sizeof(_Float16) == sizeof(uint16_t),
	"Wove f16 requires native binary16");

// Reinterpret a half word without changing its representation.
_Float16 wvrt_f16_from_bits(uint16_t wvrtbits) {
	_Float16 wvrtvalue;
	memcpy(&wvrtvalue, &wvrtbits, sizeof(wvrtvalue));
	return wvrtvalue;
}

// Copy the complete binary16 representation, including signed zero and NaN payloads.
uint16_t wvrt_f16_to_bits(_Float16 wvrtvalue) {
	uint16_t wvrtbits;
	memcpy(&wvrtbits, &wvrtvalue, sizeof(wvrtbits));
	return wvrtbits;
}

// Keep nonfinite inputs and reject finite values beyond the binary16 range.
_Float16 wvrt_f16_narrow(double wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// Clang rounds finite in-range values directly from double to half.
	if (isfinite(wvrtvalue) && (wvrtvalue < -65504.0 || wvrtvalue > 65504.0)) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "floating conversion out of range");
	}
	return (_Float16)wvrtvalue;
}
#endif

// Targets with x87 extended precision retain all 64 significand bits during conversion checks.
#ifdef WVRT_HAS_F80
// Check the original extended value before truncating to an integer.
long double wvrt_f80_to_integer(long double wvrtvalue, long double wvrtlower, long double wvrtupper,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// Ordered comparisons reject NaN as well as values outside the open interval.
	if (!(wvrtvalue > wvrtlower && wvrtvalue < wvrtupper)) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "integer conversion out of range");
	}
	return wvrtvalue;
}

#ifdef WVRT_HAS_INT256
// Round the high significand once in x87 precision, retaining the discarded bits' relation to a tie.
static long double wvrt_int256_magnitude_to_f80(wvrt_u256 magnitude, bool negative) {
	const int32_t width = 256 - wvrt_clz256(magnitude);
	const int32_t discarded = width > 64 ? width - 64 : 0;
	const uint64_t whole = (uint64_t)(magnitude >> discarded);
	long double fraction = 0.0L;
	// A quarter, half, or three quarters produces the same rounding as the original tail.
	if (discarded > 0) {
		const wvrt_u256 halfway = (wvrt_u256)1 << (discarded - 1);
		const wvrt_u256 tail = magnitude & ((halfway << 1) - 1);
		fraction = tail == 0 ? 0.0L : tail < halfway ? 0.25L : tail == halfway ? 0.5L : 0.75L;
	}
	const long double rounded = negative ? -(long double)whole - fraction : (long double)whole + fraction;
	long double scale = (long double)(UINT64_C(1) << (discarded % 64));
	// Multiplying by an exact power of two restores the exponent without altering the significand.
	for (int32_t bits = discarded / 64; bits > 0; --bits) {
		scale *= 0x1p64L;
	}
	return rounded * scale;
}

// The magnitude of INT256_MIN is representable in the unsigned domain.
long double wvrt_i256_to_f80(wvrt_i256 value) {
	const wvrt_u256 bits = (wvrt_u256)value;
	const bool negative = value < 0;
	return wvrt_int256_magnitude_to_f80(negative ? (wvrt_u256)0 - bits : bits, negative);
}

// An unsigned value rounds at the full positive magnitude.
long double wvrt_u256_to_f80(wvrt_u256 value) {
	return wvrt_int256_magnitude_to_f80(value, false);
}
#endif

// Keep nonfinite values and compare finite inputs at their original precision.
static void wvrt_check_f80_range(long double wvrtvalue, long double wvrtlimit,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// The limit is the destination's exact largest finite magnitude.
	if (isfinite(wvrtvalue) && (wvrtvalue < -wvrtlimit || wvrtvalue > wvrtlimit)) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "floating conversion out of range");
	}
}

// Round directly from extended precision to binary64 after checking its finite range.
double wvrt_f80_to_f64(long double wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrt_check_f80_range(wvrtvalue, DBL_MAX, wvrtfile, wvrtstart, wvrtend);
	return (double)wvrtvalue;
}

// Round directly from extended precision to binary32 after checking its finite range.
float wvrt_f80_to_f32(long double wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrt_check_f80_range(wvrtvalue, FLT_MAX, wvrtfile, wvrtstart, wvrtend);
	return (float)wvrtvalue;
}

// Compile the binary16 destination helper only when both ABIs are available.
#ifdef WVRT_HAS_F16
// Round directly from extended precision to binary16 after checking its finite range.
_Float16 wvrt_f80_to_f16(long double wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrt_check_f80_range(wvrtvalue, 65504.0L, wvrtfile, wvrtstart, wvrtend);
	return (_Float16)wvrtvalue;
}
#endif
#endif

// Both native binary128 representations use the same checked conversion rules.
#ifdef WVRT_HAS_F128
// Check the open truncation interval before converting the original binary128 value.
wvrt_f128 wvrt_f128_to_integer(wvrt_f128 wvrtvalue, wvrt_f128 wvrtlower, wvrt_f128 wvrtupper,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// Ordered comparisons reject NaNs and both ends of the overflow interval.
	if (!(wvrtvalue > wvrtlower && wvrtvalue < wvrtupper)) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "integer conversion out of range");
	}
	return wvrtvalue;
}

// Classify and compare at binary128 precision even when long double has fewer bits.
static void wvrt_check_f128_range(wvrt_f128 wvrtvalue, wvrt_f128 wvrtlimit,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// Nonfinite inputs keep their IEEE behavior on conversion to a narrower format.
	if (__builtin_isfinite(wvrtvalue) && (wvrtvalue < -wvrtlimit || wvrtvalue > wvrtlimit)) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "floating conversion out of range");
	}
}

// Round directly to binary64 after checking its finite limit.
double wvrt_f128_to_f64(wvrt_f128 wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrt_check_f128_range(wvrtvalue, DBL_MAX, wvrtfile, wvrtstart, wvrtend);
	return (double)wvrtvalue;
}

// Round directly to binary32 after checking its finite limit.
float wvrt_f128_to_f32(wvrt_f128 wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrt_check_f128_range(wvrtvalue, FLT_MAX, wvrtfile, wvrtstart, wvrtend);
	return (float)wvrtvalue;
}

// Extended precision has its own finite limit even when it shares binary128's exponent range.
#ifdef WVRT_HAS_F80
// Round directly to native extended precision after checking its finite limit.
long double wvrt_f128_to_f80(wvrt_f128 wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrt_check_f128_range(wvrtvalue, LDBL_MAX, wvrtfile, wvrtstart, wvrtend);
	return (long double)wvrtvalue;
}
#endif

// Compile direct half rounding when the target also supports binary16.
#ifdef WVRT_HAS_F16
// Round directly to binary16 after checking its finite limit.
_Float16 wvrt_f128_to_f16(wvrt_f128 wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrt_check_f128_range(wvrtvalue, 65504.0, wvrtfile, wvrtstart, wvrtend);
	return (_Float16)wvrtvalue;
}
#endif
#endif

// Trap at the argument that failed to meet its callee's required slice length.
void wvrt_check_slice_extent_at_span(uint32_t wvrt_length, uint32_t wvrt_expected,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	// The actual descriptor and the declared extent count the same element type.
	if (wvrt_length != wvrt_expected) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "array borrow length does not match parameter extent");
	}
}

// Expose the NUL-delimited original bytes for one synchronous native visit.
wvrt_slice wvrt_borrow_callback_path(const char *wvrt_path, int32_t wvrt_file,
	uint32_t wvrt_start, uint32_t wvrt_end) {
	// A native visit must supply a valid C string.
	if (wvrt_path == NULL) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "missing C callback path");
	}
	size_t wvrt_length = strlen(wvrt_path);
	// The borrowed Wove descriptor uses an unsigned 32-bit element count.
	if (wvrt_length > UINT32_MAX) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "C callback path is too long");
	}
	return (wvrt_slice){wvrt_path, (uint32_t)wvrt_length, 1};
}

// Publish a nullable typed out pointer only when it names the original caller record.
wvrt_c_buffered_record wvrt_c_buffered_record_out(const void *wvrt_storage, const void *wvrt_result,
	wvrt_mut_slice wvrt_scratch, size_t wvrt_extent, int32_t wvrt_status,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	// The C buffer length may cover only a prefix of the mutable input view.
	if (wvrt_scratch.wvrt_element_size != 1 ||
		wvrt_extent > (size_t)wvrt_scratch.wvrt_length || (wvrt_extent != 0 && wvrt_scratch.wvrt_items == NULL)) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "C record byte extent out of bounds");
	}
	// A C error must leave the nullable result absent.
	if (wvrt_result != NULL && (wvrt_result != wvrt_storage || wvrt_status != 0)) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "invalid caller-backed C record result");
	}
	return (wvrt_c_buffered_record){wvrt_result, {wvrt_scratch.wvrt_items, (uint32_t)wvrt_extent, 1}};
}

// Unwrapping keeps the original range and record address in the same descriptor.
wvrt_c_buffered_record wvrt_c_buffered_record_require(wvrt_c_buffered_record wvrt_value,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	(void)wvrt_require_borrow_at_span(wvrt_value.wvrt_record, wvrt_file, wvrt_start, wvrt_end);
	return wvrt_value;
}

// Reconstruct an in-bounds address from the original byte view without comparing unrelated pointers.
static wvrt_slice wvrt_buffered_bytes_from(wvrt_slice wvrt_bytes, const void *wvrt_value, size_t wvrt_width,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	uintptr_t wvrt_base = (uintptr_t)wvrt_bytes.wvrt_items;
	uintptr_t wvrt_address = (uintptr_t)wvrt_value;
	// A valid value must leave room for a complete byte or pointer slot at this address.
	if (wvrt_bytes.wvrt_element_size != 1 || wvrt_value == NULL ||
		wvrt_bytes.wvrt_items == NULL || wvrt_address < wvrt_base ||
		wvrt_width > (size_t)wvrt_bytes.wvrt_length ||
		wvrt_address - wvrt_base > (size_t)wvrt_bytes.wvrt_length - wvrt_width) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "C record member outside its byte storage");
	}
	size_t wvrt_offset = (size_t)(wvrt_address - wvrt_base);
	return (wvrt_slice){(const unsigned char *)wvrt_bytes.wvrt_items + wvrt_offset,
		wvrt_bytes.wvrt_length - (uint32_t)wvrt_offset, 1};
}

// Lend the bytes before the first NUL in the original caller-provided range.
wvrt_slice wvrt_c_buffered_string(wvrt_slice wvrt_bytes, const char *wvrt_value,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	wvrt_slice wvrt_tail = wvrt_buffered_bytes_from(wvrt_bytes, wvrt_value, 1, wvrt_file, wvrt_start, wvrt_end);
	const unsigned char *wvrt_terminator = memchr(wvrt_tail.wvrt_items, 0, (size_t)wvrt_tail.wvrt_length);
	// A terminating byte in an adjacent allocation cannot establish the string length.
	if (wvrt_terminator == NULL) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "C record string has no bounded terminator");
	}
	wvrt_tail.wvrt_length = (uint32_t)(wvrt_terminator - (const unsigned char *)wvrt_tail.wvrt_items);
	return wvrt_tail;
}

// Distinguish a null native field from a checked, possibly empty caller-backed string.
wvrt_optional_slice wvrt_c_buffered_nullable_string(wvrt_slice wvrt_bytes, const char *wvrt_value,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	// Absence evaluates no string operation and publishes no accessible payload.
	if (wvrt_value == NULL) {
		return (wvrt_optional_slice){false, {0}};
	}
	wvrt_slice wvrt_view = wvrt_c_buffered_string(wvrt_bytes, wvrt_value, wvrt_file, wvrt_start, wvrt_end);
	return (wvrt_optional_slice){true, wvrt_view};
}

// Copy the exact pointer representation from a potentially unaligned native table.
static char *wvrt_buffered_string_pointer(const unsigned char *wvrt_slot) {
	char *wvrt_value;
	memcpy(&wvrt_value, wvrt_slot, sizeof(wvrt_value));
	return wvrt_value;
}

// Validate all member pointers before publishing the count of a terminated borrowed table.
wvrt_c_buffered_strings wvrt_c_buffered_string_table(wvrt_slice wvrt_bytes, char *const *wvrt_table,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	wvrt_slice wvrt_tail = wvrt_buffered_bytes_from(wvrt_bytes, wvrt_table, sizeof(char *),
		wvrt_file, wvrt_start, wvrt_end);
	const unsigned char *wvrt_slots = wvrt_tail.wvrt_items;
	size_t wvrt_capacity = (size_t)wvrt_tail.wvrt_length / sizeof(char *);
	// Only complete in-range slots can be read, including the null pointer terminator.
	for (size_t wvrt_index = 0; wvrt_index < wvrt_capacity; ++wvrt_index) {
		char *wvrt_member = wvrt_buffered_string_pointer(wvrt_slots + wvrt_index * sizeof(char *));
		// The absent member ends the table and is excluded from the readable count.
		if (wvrt_member == NULL) {
			return (wvrt_c_buffered_strings){wvrt_slots, (uint32_t)wvrt_index, wvrt_bytes};
		}
		(void)wvrt_c_buffered_string(wvrt_bytes, wvrt_member, wvrt_file, wvrt_start, wvrt_end);
	}
	wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "C record string table has no bounded terminator");
}

// A foreign reader may dereference the original table with its native alignment requirement.
void wvrt_c_buffered_string_table_require_aligned(wvrt_slice wvrt_bytes, char *const *wvrt_table,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	wvrt_c_buffered_strings wvrt_strings = wvrt_c_buffered_string_table(wvrt_bytes, wvrt_table,
		wvrt_file, wvrt_start, wvrt_end);
	// Buffered Wove reads use byte copies. Ordinary C record readers require aligned pointers.
	if ((uintptr_t)wvrt_strings.wvrt_table % _Alignof(char *) != 0) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "unaligned C record string table for native borrow");
	}
}

// Lend a selected row after checking both its pointer slot and original string extent.
wvrt_slice wvrt_c_buffered_string_load(wvrt_c_buffered_strings wvrt_strings, uint32_t wvrt_index,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	// The checked count excludes the table's terminating null pointer.
	if (wvrt_index >= wvrt_strings.wvrt_length) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "C record string table index out of bounds");
	}
	wvrt_slice wvrt_slots = wvrt_buffered_bytes_from(wvrt_strings.wvrt_bytes, wvrt_strings.wvrt_table,
		sizeof(char *), wvrt_file, wvrt_start, wvrt_end);
	// Verify enough whole slots exist before multiplying by the pointer width.
	if ((size_t)wvrt_index >= (size_t)wvrt_slots.wvrt_length / sizeof(char *)) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "C record member outside its byte storage");
	}
	size_t wvrt_offset = (size_t)wvrt_index * sizeof(char *);
	char *wvrt_member = wvrt_buffered_string_pointer((const unsigned char *)wvrt_slots.wvrt_items + wvrt_offset);
	return wvrt_c_buffered_string(wvrt_strings.wvrt_bytes, wvrt_member, wvrt_file, wvrt_start, wvrt_end);
}

// Check reserved entries before passing a native size to the owning library.
size_t wvrt_c_string_vector_offset(int64_t wvrt_reserved, int32_t wvrt_file,
	uint32_t wvrt_start, uint32_t wvrt_end) {
	// Leave capacity for the table's terminating pointer.
	if (wvrt_reserved < 0 || (uint64_t)wvrt_reserved >= PTRDIFF_MAX / sizeof(char *)) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "invalid C string vector offset");
	}
	return (size_t)wvrt_reserved;
}

// Lend the original pointer table, excluding reserved and terminating slots.
wvrt_slice wvrt_c_string_vector(char *const *wvrt_paths, size_t wvrt_count, size_t wvrt_reserved,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	size_t wvrt_limit = PTRDIFF_MAX / sizeof(char *);
	// Validate the full counted extent before taking a pointer offset.
	if (wvrt_count > UINT32_MAX || wvrt_reserved >= wvrt_limit ||
		wvrt_count >= wvrt_limit - wvrt_reserved || (wvrt_count != 0 && wvrt_paths == NULL)) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "invalid C string vector extent");
	}
	return (wvrt_slice){wvrt_count == 0 ? NULL : wvrt_paths + wvrt_reserved,
		(uint32_t)wvrt_count, sizeof(char *)};
}

// Return one immutable string view without copying the native bytes.
wvrt_slice wvrt_c_string_vector_load(wvrt_slice wvrt_paths, uint32_t wvrt_index,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	size_t wvrt_offset = wvrt_slice_offset_at_span(wvrt_paths.wvrt_length, wvrt_index,
		wvrt_file, wvrt_start, wvrt_end);
	char *const *wvrt_items = wvrt_paths.wvrt_items;
	const char *wvrt_path = wvrt_items[wvrt_offset];
	// The bridge contract guarantees NUL termination for each counted, present row.
	if (wvrt_path == NULL) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "missing C string vector row");
	}
	size_t wvrt_length = strlen(wvrt_path);
	// Reject strings that cannot fit in a Wove byte descriptor.
	if (wvrt_length > UINT32_MAX) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "C string vector row is too long");
	}
	return (wvrt_slice){wvrt_path, (uint32_t)wvrt_length, 1};
}

// A borrowed native handle must be present before it is passed to C.
void wvrt_check_c_handle(const volatile void *wvrthandle, int32_t wvrtfile,
	uint32_t wvrtstart, uint32_t wvrtend) {
	if (wvrthandle == NULL) { wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "missing C handle"); }
}

// Guard the pointer-out slot before C can overwrite a live owned handle.
void wvrt_check_c_handle_empty(const volatile void *wvrt_handle, int32_t wvrt_file,
	uint32_t wvrt_start, uint32_t wvrt_end) {
	if (wvrt_handle != NULL) { wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "C handle is already initialized"); }
}

// Enforce a bridge-declared native field requirement before submitting the record.
void wvrt_check_c_field(int valid, int32_t file, uint32_t start, uint32_t end) {
	if (!valid) wvrt_trap_at_span(file, start, end, "unexpected C record field value");
}

// Fail before a native call can write beyond the caller's complete record.
_Noreturn void wvrt_record_capacity_trap(int32_t file, uint32_t start, uint32_t end) {
	wvrt_trap_at_span(file, start, end, "C record capacity out of bounds");
}

// Validate the requested prefix before a C call borrows the original byte storage.
void wvrt_check_c_bytes(wvrt_slice wvrtview, int64_t wvrtsize, int64_t wvrtcount,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// Each dimension is nonnegative even when the other dimension is zero.
	if (wvrtsize < 0 || wvrtcount < 0) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "negative C byte extent");
	}
	// A nonempty byte slice has a valid byte stride and a backing address.
	if (wvrtview.wvrt_length > 0 &&
		(wvrtview.wvrt_items == NULL || wvrtview.wvrt_element_size != sizeof(uint8_t))) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "invalid C byte slice");
	}
	// Compare by division so even a product above INT64_MAX cannot overflow.
	if (wvrtsize != 0 && wvrtcount > (int64_t)wvrtview.wvrt_length / wvrtsize) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "C byte extent out of bounds");
	}
}

// Enforce only an authored backing requirement, independently of accessed byte counts.
void wvrt_check_c_nonnull_byte_pointer(const void *wvrt_pointer, int32_t wvrt_file,
 uint32_t wvrt_start, uint32_t wvrt_end) {
 // A zero length is not evidence that the actual passed pointer is present.
 if (wvrt_pointer == NULL) {
  wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "null C byte pointer");
 }
}

// Reject a nonzero original count before passing absent array storage to native code.
void wvrt_check_c_null_array(bool wvrtzero, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// The compiler performs this comparison in the original captured integer type.
	if (!wvrtzero) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "nonzero count for null C array");
	}
}

// A present array with a positive-count contract must expose at least one requested element.
void wvrt_check_c_array_positive(wvrt_slice view, size_t element_size, int64_t count,
	int32_t file, uint32_t start, uint32_t end) {
	// Leave negative counts and capacity failures to the ordinary extent diagnostics.
	if (count == 0) {
		wvrt_trap_at_span(file, start, end, "zero C array extent");
	}
	wvrt_check_c_array(view, element_size, count, file, start, end);
}

// Validate a native array's element count using the original borrowed descriptor.
void wvrt_check_c_array(wvrt_slice wvrtview, size_t wvrtelement_size, int64_t wvrtcount,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// Reject a negative element count before checking the view.
	if (wvrtcount < 0) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "negative C array extent");
	}
	// Empty views need no backing address. Other views must have the declared element width.
	if (wvrtview.wvrt_length > 0 &&
		(wvrtview.wvrt_items == NULL || wvrtview.wvrt_element_size != wvrtelement_size)) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "invalid C array slice");
	}
	// Compare in elements before C receives the backing address.
	if (wvrtcount > wvrtview.wvrt_length) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "C array extent out of bounds");
	}
}

// Validate the full captured source before performing any typed pointer arithmetic or element load.
void wvrt_check_c_zero_source(wvrt_slice wvrt_view, size_t wvrt_element_size,
 int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
 wvrt_check_c_array(wvrt_view, wvrt_element_size, wvrt_view.wvrt_length, wvrt_file, wvrt_start, wvrt_end);
 // The complete byte window must be representable even on a narrower native address space.
 if (wvrt_element_size == 0 || (uintmax_t)wvrt_view.wvrt_length > SIZE_MAX / wvrt_element_size) {
  wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "invalid C zero-terminated array");
 }
}

// Preserve the original count's sign before any source access or descriptor-domain comparison.
int64_t wvrt_c_zero_count(int64_t wvrt_count, int32_t wvrt_file,
 uint32_t wvrt_start, uint32_t wvrt_end) {
 // Negative counts fail at the count argument rather than a related source or destination.
 if (wvrt_count < 0) {
  wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "negative C array extent");
 }
 return wvrt_count;
}

// Retain nonnull original backing and exact element width even for a zero-length counted source.
void wvrt_check_c_bounded_zero_source(wvrt_slice wvrt_view, size_t wvrt_element_size,
 int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
 wvrt_check_c_zero_source(wvrt_view, wvrt_element_size, wvrt_file, wvrt_start, wvrt_end);
 // A zero count suppresses reads, not the native pointer's declared backing obligation.
 if (wvrt_view.wvrt_items == NULL || wvrt_view.wvrt_element_size != wvrt_element_size) {
  wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "invalid C array slice");
 }
}

// Examine only the validated window, using the native unsigned-byte conversion.
static uint32_t wvrt_find_c_byte(wvrt_slice view, int character, uint32_t limit) {
 const unsigned char *bytes = view.wvrt_items;
 // A hit ends the scan without touching the rest of the original storage.
 for (uint32_t index = 0; index < limit; ++index) {
  // The selector is converted only for this check. The call retains its full int.
  if (bytes[index] == (unsigned char)character) {
   return index;
  }
 }
 return limit;
}

// Reject omitted variadic arguments before native code can read a missing operand.
void wvrt_check_c_omitted_tail(uintmax_t flags, uintmax_t mask, int32_t file,
 uint32_t start, uint32_t end) {
 // Partial overlap does not activate a composite requirement.
 if ((flags & mask) == mask) {
  wvrt_trap_at_span(file, start, end, "missing required C variadic arguments");
 }
}

// An unbounded native read is valid only when a matching byte exists in this view.
void wvrt_require_c_byte(wvrt_slice view, int character, int32_t file, uint32_t start, uint32_t end) {
 wvrt_check_c_bounded_zero_source(view, 1, file, start, end);
 // Exhaustion cannot grant permission to search outside the view.
 if (wvrt_find_c_byte(view, character, view.wvrt_length) == view.wvrt_length) {
  wvrt_trap_at_span(file, start, end, "missing matching byte in C array view");
 }
}

// Count the matching byte itself. A no-match path must fit the original bound.
uint32_t wvrt_c_byte_prefix(wvrt_slice view, int character, int64_t count,
 int32_t file, uint32_t start, uint32_t end) {
 wvrt_check_c_bounded_zero_source(view, 1, file, start, end);
 const uint32_t limit = count < (int64_t)view.wvrt_length ? (uint32_t)count : view.wvrt_length;
 const uint32_t index = wvrt_find_c_byte(view, character, limit);
 // A position strictly below the limit leaves space for the inclusive length.
 if (index < limit) {
  return index + UINT32_C(1);
 }
 wvrt_check_c_array(view, 1, count, file, start, end);
 return limit;
}

// Validate the writable backing even when the counted copy touches no bytes.
void wvrt_check_c_byte_destination(wvrt_slice view, uint32_t prefix,
 int32_t file, uint32_t start, uint32_t end) {
 wvrt_check_c_bounded_zero_source(view, 1, file, start, end);
 wvrt_check_c_array(view, 1, prefix, file, start, end);
}

// A fitting zero position leaves room for its inclusive count in the same descriptor domain.
uint32_t wvrt_c_zero_prefix(uint32_t wvrt_prefix, uint32_t wvrt_length,
 int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
 // Only an element inside the original source view can supply the terminator.
 if (wvrt_prefix >= wvrt_length) {
  wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "missing zero in C array view");
 }
 return wvrt_prefix + UINT32_C(1);
}

// Preserve the original prefix while requiring already initialized writable elements inside the supplied view.
void wvrt_check_c_array_spare(wvrt_slice wvrt_view, uint32_t wvrt_count, uint32_t wvrt_spare,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	// Subtract only after prefix validation; neither a MAX count nor a MAX spare amount can wrap an addition.
	if (wvrt_count > wvrt_view.wvrt_length || wvrt_spare > wvrt_view.wvrt_length - wvrt_count) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "insufficient C array spare capacity");
	}
}

// A trusted no-access promise may suppress this one width obligation, never other bounds.
void wvrt_check_c_element_size(bool wvrt_valid, int32_t wvrt_file,
	uint32_t wvrt_start, uint32_t wvrt_end) {
	// An original signed or wide width must equal the target element representation exactly.
	if (!wvrt_valid) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "C element size mismatch");
	}
}

// Validate an original character view without copying, appending, or changing native errno.
void wvrt_check_c_cstr_view(wvrt_slice wvrtview,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// An empty present view cannot contain its required terminator.
	if (wvrtview.wvrt_length == 0) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "missing NUL in C string view");
	}
	// The admitted Wove element must still have its expected runtime representation.
	if (wvrtview.wvrt_items == NULL || wvrtview.wvrt_element_size != 1) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "invalid C string view");
	}
	int wvrt_saved_errno = errno;
	const void *wvrt_zero = memchr(wvrtview.wvrt_items, 0, wvrtview.wvrt_length);
	errno = wvrt_saved_errno;
	// Only the supplied view contributes storage to the bounded search.
	if (wvrt_zero == NULL) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "missing NUL in C string view");
	}
}

// Reject a selected bounded contract before loading any member without an exact static pair.
void wvrt_missing_c_source_pair(int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "unproved original C string window");
}

// Check the exclusive endpoint only after static proof has established the same original array/window.
void wvrt_check_c_cstr_end(wvrt_slice wvrt_view, const void *wvrt_endpoint,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	// Null-backed emptiness is distinct from a present zero-width window.
	if (wvrt_view.wvrt_items == NULL || wvrt_endpoint == NULL || wvrt_view.wvrt_element_size != 1) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "invalid original C string window");
	}
	bool wvrt_present = false;
	(void)wvrt_native_byte_position(wvrt_endpoint, wvrt_view, &wvrt_present);
	// The constructor and exact static relation establish subtraction provenance, never pointer comparisons.
	if (!wvrt_present) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "C string endpoint outside original window");
	}
}

// A selected input record is mandatory even when the unchanged native output count is zero.
void wvrt_missing_c_record_range_record(int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
 wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "missing first C array record");
}

// Validate original signed offsets in the descriptor domain without shifting the native source base.
void wvrt_check_c_record_range(wvrt_slice wvrt_view, int64_t wvrt_first, int64_t wvrt_last,
 int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
 // Even an empty interval must retain a real original byte view.
 if (wvrt_view.wvrt_items == NULL || wvrt_view.wvrt_element_size != 1) {
  wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "invalid original C string window");
 }
 // Wide or negative offsets cannot wrap into a fitting endpoint; equality admits empty and one-past intervals.
 if (wvrt_first < 0 || wvrt_last < wvrt_first || wvrt_last > wvrt_view.wvrt_length) {
  wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "C string interval outside original window");
 }
}

// Copy a nonempty fixed value while the result pointer's declared storage is live.
void wvrt_copy_c_array_snapshot_at_span(void *wvrt_destination, const void *wvrt_source, size_t wvrt_bytes,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	// A positive extent requires a nonnull pointer to readable storage.
	if (wvrt_source == NULL) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "null C array snapshot result");
	}
	memcpy(wvrt_destination, wvrt_source, wvrt_bytes);
}

// Check every argument before allocating one short-lived backing store for the call.
char *wvrt_cstr_prepare(wvrt_cstr_argument *wvrtarguments, size_t wvrtcount) {
	if (wvrtcount == 0) { return NULL; }
	size_t wvrt_total = 0;
	// Validate byte views and the shared allocation extent before touching any bytes.
	for (size_t wvrt_i = 0; wvrt_i < wvrtcount; ++wvrt_i) {
		const wvrt_cstr_argument *wvrt_argument = &wvrtarguments[wvrt_i];
		const wvrt_slice wvrt_view = wvrt_argument->wvrt_view;
		// Empty views can use a null address. Nonempty views require byte storage.
		if (wvrt_view.wvrt_length > 0 &&
			(wvrt_view.wvrt_items == NULL || wvrt_view.wvrt_element_size != sizeof(uint8_t))) {
			wvrt_trap_at_span(wvrt_argument->wvrt_file, wvrt_argument->wvrt_start, wvrt_argument->wvrt_end,
				"invalid C string byte slice");
		}
		// Allow one additional byte for each argument's final NUL.
		if ((uintmax_t)wvrt_view.wvrt_length >= SIZE_MAX - wvrt_total) {
			wvrt_trap_at_span(wvrt_argument->wvrt_file, wvrt_argument->wvrt_start, wvrt_argument->wvrt_end,
				"C string allocation size overflow");
		}
		const size_t wvrt_length = (size_t)wvrt_view.wvrt_length;
		// Checked conversion rejects embedded NUL before entering native code.
		if (wvrt_argument->wvrt_checked && wvrt_length != 0 && memchr(wvrt_view.wvrt_items, 0, wvrt_length) != NULL) {
			wvrt_trap_at_span(wvrt_argument->wvrt_file, wvrt_argument->wvrt_start, wvrt_argument->wvrt_end,
				"embedded NUL in C string argument");
		}
		wvrt_total += wvrt_length + 1;
	}
	char *wvrt_storage = malloc(wvrt_total);
	// The first argument owns the allocation diagnostic for this call's scratch.
	if (wvrt_storage == NULL) {
		wvrt_trap_at_span(wvrtarguments[0].wvrt_file, wvrtarguments[0].wvrt_start, wvrtarguments[0].wvrt_end,
			"could not allocate C string arguments");
	}
	char *wvrt_next = wvrt_storage;
	// All copied strings remain live simultaneously until the native call returns.
	for (size_t wvrt_i = 0; wvrt_i < wvrtcount; ++wvrt_i) {
		wvrt_cstr_argument *wvrt_argument = &wvrtarguments[wvrt_i];
		const size_t wvrt_length = (size_t)wvrt_argument->wvrt_view.wvrt_length;
		if (wvrt_length != 0) { memcpy(wvrt_next, wvrt_argument->wvrt_view.wvrt_items, wvrt_length); }
		wvrt_next[wvrt_length] = '\0';
		wvrt_argument->wvrt_value = wvrt_next;
		wvrt_next += wvrt_length + 1;
	}
	return wvrt_storage;
}

// Measure an element address without subtracting pointers that may have unrelated provenance.
static bool wvrt_c_end_position(const void *wvrtinput, const void *wvrtend, size_t wvrtelement_size,
	uint32_t wvrtlength, uint32_t *wvrtposition) {
	const uintptr_t wvrt_start = (uintptr_t)wvrtinput;
	const uintptr_t wvrt_end = (uintptr_t)wvrtend;
	if (wvrtend == NULL || wvrt_end < wvrt_start || wvrtelement_size == 0) { return false; }
	const uintptr_t wvrt_distance = wvrt_end - wvrt_start;
	// Only complete elements through the terminator are valid end positions.
	if (wvrt_distance % wvrtelement_size != 0 || wvrt_distance / wvrtelement_size > (uintptr_t)wvrtlength) {
		return false;
	}
	*wvrtposition = (uint32_t)(wvrt_distance / wvrtelement_size);
	return true;
}

// Trust the bridge's original same-array/window promise; never dereference the cursor.
uint32_t wvrt_native_byte_position(const void *cursor, wvrt_slice source, bool *present) {
	*present = false;
	// Prove every valid distance representable before any pointer subtraction.
	if (cursor == NULL || (uintmax_t)source.wvrt_length > (uintmax_t)PTRDIFF_MAX) {
		return 0;
	}
	const unsigned char *base = (const unsigned char *)source.wvrt_items;
	const unsigned char *end = (const unsigned char *)cursor;
	// Empty non-null windows use equality only; never perform arithmetic on NULL.
	if (source.wvrt_length == 0) {
		*present = base != NULL && end == base;
		return 0;
	}
	// A null original descriptor supplies no valid subtraction premise.
	if (base == NULL) {
		return 0;
	}
	const ptrdiff_t distance = end - base;
	// The trusted contract permits one-past; retain signed bounds before conversion.
	if (distance < 0 || (uintmax_t)distance > (uintmax_t)source.wvrt_length ||
		(uintmax_t)distance > (uintmax_t)UINT32_MAX) {
		return 0;
	}
	*present = true;
	return (uint32_t)distance;
}

// Trust the bridge's original same-array/window promise; never dereference the cursor.
uint32_t wvrt_native_char_position(const void *cursor, wvrt_slice source, bool *present) {
	*present = false;
	// Prove every valid distance representable before any pointer subtraction.
	if (cursor == NULL || (uintmax_t)source.wvrt_length > (uintmax_t)PTRDIFF_MAX) {
		return 0;
	}
	const char *base = (const char *)source.wvrt_items;
	const char *end = (const char *)cursor;
	// Empty non-null windows use equality only; never perform arithmetic on NULL.
	if (source.wvrt_length == 0) {
		*present = base != NULL && end == base;
		return 0;
	}
	// A null original descriptor supplies no valid subtraction premise.
	if (base == NULL) {
		return 0;
	}
	const ptrdiff_t distance = end - base;
	// The trusted contract permits one-past; retain signed bounds before conversion.
	if (distance < 0 || (uintmax_t)distance > (uintmax_t)source.wvrt_length ||
		(uintmax_t)distance > (uintmax_t)UINT32_MAX) {
		return 0;
	}
	*present = true;
	return (uint32_t)distance;
}

// Return the distance into the prepared input, including its terminating byte's position.
uint32_t wvrt_cstr_offset(const wvrt_cstr_argument *wvrtinput, const char *wvrtend) {
	uint32_t wvrt_position;
	// Retain the original C-string error and location.
	if (!wvrt_c_end_position(wvrtinput->wvrt_value, wvrtend, 1,
		wvrtinput->wvrt_view.wvrt_length, &wvrt_position)) {
		wvrt_trap_at_span(wvrtinput->wvrt_file, wvrtinput->wvrt_start, wvrtinput->wvrt_end,
			"C string end pointer outside input");
	}
	return wvrt_position;
}

// Project a call-scoped pointer into the checked copy without exposing the pointer to Wove.
uint32_t wvrt_c_terminated_array_offset(const void *wvrtinput, const void *wvrtend, uint32_t wvrtlength,
	size_t wvrtelement_size, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend_span) {
	uint32_t wvrt_position;
	// Diagnose missing, out-of-range, and non-element addresses at the original input.
	if (!wvrt_c_end_position(wvrtinput, wvrtend, wvrtelement_size, wvrtlength, &wvrt_position)) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend_span, "C terminated array end pointer is not an input element");
	}
	return wvrt_position;
}

// Restore only the original view bytes and keep the native call's errno.
void wvrt_cstr_copy_back(wvrt_mut_slice wvrtview, const char *wvrtvalue) {
	if (wvrtview.wvrt_length == 0) { return; }
	const int wvrt_saved_errno = errno;
	memcpy(wvrtview.wvrt_items, wvrtvalue, (size_t)wvrtview.wvrt_length);
	errno = wvrt_saved_errno;
}

// Release the call's temporary storage while retaining the native call's errno.
void wvrt_cstr_drop(char *wvrtstorage) {
	const int wvrt_saved_errno = errno;
	free(wvrtstorage);
	errno = wvrt_saved_errno;
}

// Copy byte rows into one call-scoped allocation for the table and terminated payloads.
char *const *wvrt_cstrs_prepare(wvrt_slice wvrtrows, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// Require the exact row descriptor before interpreting its backing storage.
	if (wvrtrows.wvrt_element_size != sizeof(wvrt_array *) ||
		(wvrtrows.wvrt_length > 0 && wvrtrows.wvrt_items == NULL)) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "invalid C string vector");
	}
	const size_t wvrt_count = (size_t)wvrtrows.wvrt_length;
	// Reserve one pointer for the terminating null, including for a zero-row vector.
	if (wvrt_count >= SIZE_MAX / sizeof(char *)) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "C string vector allocation size overflow");
	}
	const size_t wvrt_table_size = (wvrt_count + 1) * sizeof(char *);
	size_t wvrt_size = wvrt_table_size;
	wvrt_array *const *wvrt_rows = wvrtrows.wvrt_items;
	// Validate every row and measure its full terminated size before allocating.
	for (size_t wvrt_i = 0; wvrt_i < wvrt_count; ++wvrt_i) {
		const wvrt_array *wvrt_row = wvrt_rows[wvrt_i];
		// An unfilled row has no byte storage, unlike an owned zero-length row.
		if (wvrt_row == NULL) {
			wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "uninitialized byte row");
		}
		const size_t wvrt_length = (size_t)wvrt_row->wvrt_length;
		// Native C strings cannot preserve an embedded NUL.
		if (wvrt_length > 0 && memchr(wvrt_row->wvrt_items, 0, wvrt_length) != NULL) {
			wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "embedded NUL in C string vector argument");
		}
		// Include the trailing NUL for each row in the total allocation size.
		if (wvrt_length >= SIZE_MAX - wvrt_size) {
			wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "C string vector allocation size overflow");
		}
		wvrt_size += wvrt_length + 1;
	}
	char **wvrt_table = malloc(wvrt_size);
	if (wvrt_table == NULL) { wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "could not allocate C string vector"); }
	char *wvrt_payload = (char *)wvrt_table + wvrt_table_size;
	// Keep each copied row distinct, including an empty row's terminating byte.
	for (size_t wvrt_i = 0; wvrt_i < wvrt_count; ++wvrt_i) {
		const wvrt_array *wvrt_row = wvrt_rows[wvrt_i];
		const size_t wvrt_length = (size_t)wvrt_row->wvrt_length;
		wvrt_table[wvrt_i] = wvrt_payload;
		if (wvrt_length > 0) { memcpy(wvrt_payload, wvrt_row->wvrt_items, wvrt_length); }
		wvrt_payload[wvrt_length] = '\0';
		wvrt_payload += wvrt_length + 1;
	}
	wvrt_table[wvrt_count] = NULL;
	return wvrt_table;
}

// Release a generated table and its adjacent bytes while preserving the native errno.
void wvrt_cstrs_drop(char *const *wvrt_table) {
	wvrt_cstr_drop((char *)wvrt_table);
}

// Report a host argument conversion failure before calling the Wove entry.
static int wvrt_host_arguments_error(void) {
	fputs("runtime error: could not capture host arguments\n", stderr);
	return EXIT_FAILURE;
}

// Lend descriptors backed by the original host strings for the duration of the entry.
int wvrt_run_host_entry(int argc, char **argv, int32_t (*entry)(wvrt_slice)) {
	// The number of rows must fit an unsigned Wove view and the C allocation.
	if (argc < 0 || (uintmax_t)argc > UINT32_MAX || (uintmax_t)argc > SIZE_MAX / sizeof(wvrt_slice)) {
		return wvrt_host_arguments_error();
	}
	if (argc == 0) { return entry((wvrt_slice){NULL, 0, sizeof(wvrt_slice)}); }
	if (argv == NULL) { return wvrt_host_arguments_error(); }
	// Invocations with just the executable name need only one stack descriptor.
	wvrt_slice single_row;
	wvrt_slice *rows = argc == 1 ? &single_row : malloc((size_t)argc * sizeof(*rows));
	if (rows == NULL) { return wvrt_host_arguments_error(); }
	// Each row excludes its C terminator and retains the host's byte spelling.
	for (int index = 0; index < argc; ++index) {
		const char *argument = argv[index];
		const size_t length = argument == NULL ? 0 : strlen(argument);
		// A missing string or an unrepresentable row cannot be exposed as a Wove view.
		if (argument == NULL || (uintmax_t)length > UINT32_MAX) {
			if (rows != &single_row) { free(rows); }
			return wvrt_host_arguments_error();
		}
		rows[index] = (wvrt_slice){argument, (uint32_t)length, sizeof(uint8_t)};
	}
	const int32_t status = entry((wvrt_slice){rows, (uint32_t)argc, sizeof(*rows)});
	if (rows != &single_row) { free(rows); }
	return status;
}

// Preserve C object alignment, including native types with extended alignment.
// The caller owns failure handling, so a newly acquired foreign resource can be closed.
static void *wvrt_calloc(size_t wvrtcount, size_t wvrtsize, size_t wvrtalignment) {
	if (wvrtcount > SIZE_MAX / wvrtsize) { errno = ENOMEM; return NULL; }
	if (wvrtalignment <= _Alignof(max_align_t)) { return calloc(wvrtcount, wvrtsize); }
	size_t wvrt_bytes = wvrtcount * wvrtsize;
	size_t wvrt_padding = (wvrtalignment - wvrt_bytes % wvrtalignment) % wvrtalignment;
	if (wvrt_bytes > SIZE_MAX - wvrt_padding) { errno = ENOMEM; return NULL; }
	wvrt_bytes += wvrt_padding;
	void *wvrt_storage = aligned_alloc(wvrtalignment, wvrt_bytes);
	if (wvrt_storage != NULL) { memset(wvrt_storage, 0, wvrt_bytes); }
	return wvrt_storage;
}

// Copy the validated view and reserve a correctly aligned native terminator.
void *wvrt_c_terminated_array_copy(wvrt_slice wvrtview, size_t wvrtelement_size, size_t wvrtalignment,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrt_check_c_array(wvrtview, wvrtelement_size, wvrtview.wvrt_length, wvrtfile, wvrtstart, wvrtend);
	const size_t wvrt_length = (size_t)wvrtview.wvrt_length;
	// Prove space for the terminator before addition or byte-size multiplication.
	if (wvrtelement_size == 0 || wvrt_length == SIZE_MAX ||
		wvrt_length + 1 > SIZE_MAX / wvrtelement_size) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "C terminated array size overflow");
	}
	const int wvrt_saved_errno = errno;
	void *wvrt_storage = wvrt_calloc(wvrt_length + 1, wvrtelement_size, wvrtalignment);
	// Allocation belongs to the original argument's source span.
	if (wvrt_storage == NULL) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "could not allocate C terminated array");
	}
	if (wvrt_length != 0) { memcpy(wvrt_storage, wvrtview.wvrt_items, wvrt_length * wvrtelement_size); }
	errno = wvrt_saved_errno;
	return wvrt_storage;
}

// Release an invalid copy before reporting the embedded zero.
_Noreturn void wvrt_c_terminated_array_embedded_zero(void *wvrtcopy,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	free(wvrtcopy);
	wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "embedded zero in C terminated array");
}

// One authored predicate owns actual unavailable, staged and successfully initialized evidence states.
typedef enum {
 WVRT_INIT_BIT_UNAVAILABLE,
 WVRT_INIT_BIT_PENDING_CLEAR,
 WVRT_INIT_BIT_PENDING_SET,
 WVRT_INIT_BIT_READY_CLEAR,
 WVRT_INIT_BIT_READY_SET
} wvrt_init_bit_evidence;

// A cleanup obligation alone never implies a readable or replaceable native vector.
typedef enum {
	WVRT_VECTOR_UNTRACKED, WVRT_VECTOR_COMPLETE, WVRT_VECTOR_PARTIAL, WVRT_VECTOR_CLEANUP_ONLY
} wvrt_vector_result;
typedef enum { WVRT_VECTOR_FRESH, WVRT_VECTOR_APPEND, WVRT_VECTOR_REUSE } wvrt_vector_operation;
typedef enum { WVRT_VECTOR_PLAIN, WVRT_VECTOR_PREFIXED } wvrt_vector_layout;

// Keep native object storage stable until the Wove owner is released.
// This local protocol permits one outstanding acquisition, independently of initialization.
typedef enum { WVRT_IDLE, WVRT_HELD } wvrt_hold_state;

typedef enum { WVRT_NO_TAIL, WVRT_MEMBER_TAIL, WVRT_PREFIX_TAIL, WVRT_ALLOCATED_TAIL } wvrt_tail_layout;

struct wvrt_c_storage {
	wvrt_tail_layout tail_layout;
	size_t region_length;
	wvrt_hold_state hold;
	int32_t hold_file;
	uint32_t hold_start, hold_end;
	wvrt_vector_result wvrt_result;
	wvrt_vector_operation wvrt_operation;
	wvrt_vector_layout wvrt_layout;
	size_t wvrt_prefix;
	void *wvrt_data;
	_Bool wvrt_active;
	_Bool wvrt_init_completed;
 wvrt_init_bit_evidence wvrt_init_bit;
 const unsigned char *wvrt_init_bit_key;
	size_t wvrt_tail_capacity;
	uint32_t payload_limit;
	size_t wvrt_tail_offset;
	size_t wvrt_count_offset;
};

// Allocate an inactive owner and zeroed storage at the actual C type's alignment.
wvrt_c_storage *wvrt_c_storage_new(size_t wvrt_size, size_t wvrt_alignment,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	wvrt_c_storage *wvrt_storage = malloc(sizeof *wvrt_storage);
	// A complete native object has a nonzero size and alignment.
	if (wvrt_storage == NULL || wvrt_size == 0 || wvrt_alignment == 0) {
		free(wvrt_storage);
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "could not allocate C storage");
	}
	wvrt_storage->wvrt_data = wvrt_calloc(1, wvrt_size, wvrt_alignment);
	// Nothing owns the raw allocation if the constructor cannot finish.
	if (wvrt_storage->wvrt_data == NULL) {
		free(wvrt_storage);
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "could not allocate C storage");
	}
	wvrt_storage->wvrt_result = WVRT_VECTOR_UNTRACKED;
	wvrt_storage->region_length = 0;
	wvrt_storage->wvrt_layout = WVRT_VECTOR_PLAIN;
	wvrt_storage->wvrt_operation = WVRT_VECTOR_FRESH;
	wvrt_storage->hold = WVRT_IDLE;
	wvrt_storage->wvrt_prefix = 0;
	wvrt_storage->wvrt_active = 0;
	wvrt_storage->wvrt_init_completed = 0;
 wvrt_storage->wvrt_init_bit = WVRT_INIT_BIT_UNAVAILABLE;
 wvrt_storage->wvrt_init_bit_key = NULL;
	wvrt_storage->wvrt_tail_capacity = 0;
	wvrt_storage->payload_limit = 0;
	wvrt_storage->wvrt_tail_offset = 0;
	wvrt_storage->tail_layout = WVRT_NO_TAIL;
	wvrt_storage->wvrt_count_offset = 0;
	return wvrt_storage;
}

// Reserve an empty output without reading its uninitialized pointer.
wvrt_deferred_output wvrt_output_begin(wvrt_c_storage *slot, size_t *count,
	int32_t file, uint32_t start, uint32_t end) {
	wvrt_c_storage_access(slot, 1, file, start, end);
	return (wvrt_deferred_output){slot, count, *count};
}

// An unsuccessful producer retains no loans or readable result.
void wvrt_output_setup(wvrt_deferred_output output, const void *handle) {
	if (!handle) *output.count = output.previous;
}

// Failure of setup or close leaves both outputs unspecified. Restore the original count without reading either.
int wvrt_output_end(wvrt_deferred_output output, int status) {
	// No intermediate flush transfers ownership.
	if (status != 0) {
		*output.count = output.previous;
		return status;
	}
	output.slot->wvrt_tail_capacity = *output.count;
	output.slot->wvrt_active = 1;
	return status;
}

// Do not narrow the final native element count until the caller asks for a Wove length.
uint32_t wvrt_output_count(wvrt_c_storage *slot, int32_t file, uint32_t start, uint32_t end) {
	wvrt_c_storage_access(slot, 0, file, start, end);
	if (slot->wvrt_tail_capacity > UINT32_MAX) wvrt_record_capacity_trap(file, start, end);
	return (uint32_t)slot->wvrt_tail_capacity;
}

// Check the index against the final element count before accessing any native pointer.
void *wvrt_output_at(wvrt_c_storage *slot, uint32_t index, int32_t file, uint32_t start, uint32_t end) {
	if (index >= wvrt_output_count(slot, file, start, end)) wvrt_record_capacity_trap(file, start, end);
	return slot->wvrt_data;
}

// A retained allocation after failure is present but does not publish any readable bytes.
_Bool wvrt_slot_present(const wvrt_c_storage *slot) {
	if (slot && slot->tail_layout == WVRT_ALLOCATED_TAIL) return *(char **)slot->wvrt_data != NULL;
	return wvrt_c_storage_active(slot);
}

// Only a successful native writer establishes a table. Failed output is unspecified.
void wvrt_records_finish(wvrt_c_storage *slot, int32_t result) {
	if (result < 0) return;
	slot->payload_limit = (uint32_t)result;
	slot->wvrt_active = 1;
}

// Do not load the output pointer of a failed or unused slot.
uint32_t wvrt_records_count(const wvrt_c_storage *slot) {
	return wvrt_c_storage_active(slot) ? slot->payload_limit : 0;
}

// Keep automatic cleanup invisible to native error reporting.
void wvrt_record_free(void *allocation) {
	int saved = errno;
	free(allocation);
	errno = saved;
}

// An allocating writer requires an empty slot. A resizing writer must reuse the last actual capacity.
void wvrt_allocated_prepare(wvrt_c_storage *slot, const size_t *capacity,
	int32_t file, uint32_t start, uint32_t end) {
	// Initialize a fresh slot explicitly before its first native use.
	if (slot->tail_layout != WVRT_ALLOCATED_TAIL) {
		*(char **)slot->wvrt_data = NULL;
		slot->tail_layout = WVRT_ALLOCATED_TAIL;
	}
	// A count supplied by the caller cannot enlarge an existing allocation or detach it from its owner.
	if (*(char **)slot->wvrt_data && (!capacity || !*capacity || *capacity != slot->wvrt_tail_capacity)) {
		wvrt_trap_at_span(file, start, end, "native allocation already occupied or capacity changed");
	}
	slot->wvrt_active = 0;
}

// A failed resize can leave an allocation to free. A failed fresh output is unspecified and must not be read.
void wvrt_allocated_finish(wvrt_c_storage *slot, const size_t *capacity, intmax_t result) {
	// Never inspect the pointer left by an unsuccessful allocation-only call.
	if (!capacity && result < 0) {
		*(char **)slot->wvrt_data = NULL;
		return;
	}
	slot->wvrt_tail_capacity = capacity ? *capacity : (size_t)result + 1;
	if (result < 0 || !*(char **)slot->wvrt_data || (uintmax_t)result >= slot->wvrt_tail_capacity) return;
	if ((uintmax_t)result > UINT32_MAX) return;
	slot->payload_limit = (uint32_t)result;
	slot->wvrt_active = 1;
}

// Fail before narrowing a supplied integer into the declared native prefix.
_Noreturn void wvrt_prefix_range(int32_t file, uint32_t start, uint32_t end) {
	wvrt_trap_at_span(file, start, end, "native prefix out of range");
}

// Allocate one aligned integer and exactly the requested payload capacity.
wvrt_c_storage *wvrt_prefix_new(size_t width, size_t alignment, uint32_t capacity,
	int32_t file, uint32_t start, uint32_t end) {
	size_t extent;
	if (__builtin_add_overflow(width, capacity, &extent)) wvrt_record_capacity_trap(file, start, end);
	wvrt_c_storage *owner = wvrt_c_storage_new(extent, alignment, file, start, end);
	owner->tail_layout = WVRT_PREFIX_TAIL;
	owner->wvrt_tail_offset = width;
	owner->wvrt_tail_capacity = capacity;
	return owner;
}

// Initialize the whole native prefix and just the bytes supplied by the caller.
void wvrt_prefix_fill(wvrt_c_storage *owner, const void *prefix, wvrt_slice bytes) {
	memcpy(owner->wvrt_data, prefix, owner->wvrt_tail_offset);
	// Empty payloads do not require a source pointer.
	if (bytes.wvrt_length) {
		memcpy((unsigned char *)owner->wvrt_data + owner->wvrt_tail_offset, bytes.wvrt_items, bytes.wvrt_length);
	}
	owner->payload_limit = bytes.wvrt_length;
	owner->wvrt_active = 1;
}

// Do not lend unused capacity to a reader, even when the previous receive was short.
void wvrt_prefix_check(wvrt_c_storage *owner, uint32_t count, int32_t file, uint32_t start, uint32_t end) {
	wvrt_c_storage_access(owner, 0, file, start, end);
	if (count > owner->payload_limit) wvrt_record_capacity_trap(file, start, end);
}

// Revoke any previous extent before the native writer receives the original storage.
void wvrt_prefix_receive(wvrt_c_storage *owner, uint32_t count, int32_t file, uint32_t start, uint32_t end) {
	if (!owner || count > owner->wvrt_tail_capacity) wvrt_record_capacity_trap(file, start, end);
	owner->wvrt_active = 0;
	owner->payload_limit = count;
}

// A nonnegative native count publishes the prefix and exactly that many bytes.
void wvrt_prefix_finish(wvrt_c_storage *owner, uint32_t result) {
	if (result > owner->payload_limit) return;
	owner->payload_limit = result;
	owner->wvrt_active = 1;
}

// Keep the acquired address in a slot separate from its active state and original extent.
wvrt_c_storage *wvrt_region_reserve(size_t length, int32_t file, uint32_t start, uint32_t end) {
	int saved = errno;
	wvrt_c_storage *slot = wvrt_c_storage_new(sizeof(void *), _Alignof(void *), file, start, end);
	slot->region_length = length;
	errno = saved;
	return slot;
}

// Zero can be a live address. Only the declared all-ones sentinel indicates failure.
wvrt_c_storage *wvrt_region_publish(wvrt_c_storage *slot, void *address) {
	*(void **)slot->wvrt_data = address;
	slot->wvrt_active = address != (void *)(intptr_t)-1;
	return slot;
}

// Automatic cleanup always uses the same length as the original acquisition.
size_t wvrt_region_size(const wvrt_c_storage *slot) {
	return slot->region_length;
}

// Preserve the live owner for a later retry after any nonzero release status.
void wvrt_region_release(wvrt_c_storage *slot, int status) {
	if (status == 0) slot->wvrt_active = 0;
}

// A base-address operation may cover only a prefix of the original range.
void wvrt_region_limit(wvrt_c_storage *slot, size_t count, int32_t file, uint32_t start, uint32_t end) {
	wvrt_c_storage_access(slot, 0, file, start, end);
	if (count > slot->region_length) wvrt_record_capacity_trap(file, start, end);
}

// A partial unmap would split ownership and invalidate whole-range cleanup.
void wvrt_region_exact(wvrt_c_storage *slot, size_t count, int32_t file, uint32_t start, uint32_t end) {
	wvrt_c_storage_access(slot, 0, file, start, end);
	if (count != slot->region_length) wvrt_record_capacity_trap(file, start, end);
}

// Reject replacement flags before native entry without modifying the captured value.
void wvrt_region_flags(unsigned int flags, unsigned int mask, int32_t file, uint32_t start, uint32_t end) {
	if (flags & mask) wvrt_trap_at_span(file, start, end, "forbidden native flags");
}

// Allocate the full header and the requested byte tail at the native alignment.
wvrt_c_storage *wvrt_c_storage_new_tail(size_t wvrt_size, size_t wvrt_alignment,
	size_t wvrt_tail, size_t wvrt_count, uint32_t wvrt_capacity,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	// The report must lie in the header. Its width also bounds the writable capacity.
	if (wvrt_tail > wvrt_size || wvrt_count > wvrt_tail ||
		sizeof(uint32_t) > wvrt_tail - wvrt_count ||
		(uintmax_t)wvrt_capacity > SIZE_MAX - wvrt_tail) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "invalid C byte-tail extent");
	}
	size_t wvrt_extent = wvrt_tail + (size_t)wvrt_capacity;
	// A native layout may pad the fixed header beyond the first byte of its tail.
	if (wvrt_extent < wvrt_size) { wvrt_extent = wvrt_size; }
	wvrt_c_storage *wvrt_storage = wvrt_c_storage_new(wvrt_extent, wvrt_alignment,
		wvrt_file, wvrt_start, wvrt_end);
	wvrt_storage->wvrt_tail_capacity = (size_t)wvrt_capacity;
	wvrt_storage->tail_layout = WVRT_MEMBER_TAIL;
	wvrt_storage->wvrt_tail_offset = wvrt_tail;
	wvrt_storage->wvrt_count_offset = wvrt_count;
	return wvrt_storage;
}

// Read the native count without treating it as a validated tail span.
uint32_t wvrt_c_storage_tail_report(const wvrt_c_storage *wvrt_storage,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	// An initializer can report a required size even when the object is inactive.
	if (wvrt_storage == NULL || wvrt_storage->tail_layout == WVRT_NO_TAIL) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "missing C byte-tail storage");
	}
	// Allocation ownership can survive a failed writer, but the previous contents cannot.
	if (wvrt_storage->tail_layout == WVRT_ALLOCATED_TAIL) {
		if (!wvrt_storage->wvrt_active) wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "unreadable native allocation");
		return wvrt_storage->payload_limit;
	}
	// Prefix records have no count field. Only a completed transfer supplies a readable length.
	if (wvrt_storage->tail_layout == WVRT_PREFIX_TAIL) {
		if (!wvrt_storage->wvrt_active) wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "inactive native prefix");
		return wvrt_storage->payload_limit;
	}
	uint32_t wvrt_count;
	memcpy(&wvrt_count, (const unsigned char *)wvrt_storage->wvrt_data +
		wvrt_storage->wvrt_count_offset, sizeof wvrt_count);
	return wvrt_count;
}

// Require inactive storage for initialization and an active object for ordinary access.
static void wvrt_c_storage_require_state(const wvrt_c_storage *wvrt_storage, _Bool wvrt_initializing,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	// Check the owner before accessing its lifetime state.
	if (wvrt_storage == NULL) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "missing C storage");
	}
	// The initialization status controls which operations may take its address.
	if (wvrt_storage->wvrt_active == wvrt_initializing) {
		const char *wvrt_problem = wvrt_initializing ? "C storage is already initialized" : "C storage is not initialized";
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, wvrt_problem);
	}
}

// Permit one direct preparation write without reading native contents or changing counts or lifecycle bits.
void *wvrt_c_storage_prepare_data(wvrt_c_storage *wvrt_storage,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	wvrt_c_storage_require_state(wvrt_storage, 1, wvrt_file, wvrt_start, wvrt_end);
 wvrt_c_storage_invalidate_init_bit(wvrt_storage);
	return wvrt_storage->wvrt_data;
}

// Check the count that a read or native loan will use against the original capacity.
static uint32_t wvrt_c_storage_checked_tail_count(const wvrt_c_storage *wvrt_storage,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	uint32_t wvrt_count = wvrt_c_storage_tail_report(wvrt_storage, wvrt_file, wvrt_start, wvrt_end);
	// The native report can grow independently of the allocation.
	if (wvrt_count > wvrt_storage->wvrt_tail_capacity) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "native byte-tail length exceeds capacity");
	}
	return wvrt_count;
}

// Invalidate predicate evidence at a supported mutation frontier without allocating, failing or changing errno.
void wvrt_c_storage_invalidate_init_bit(wvrt_c_storage *wvrt_storage) {
 // Missing nullable storage has no predicate evidence to invalidate.
 if (wvrt_storage != NULL) {
  wvrt_storage->wvrt_init_bit = WVRT_INIT_BIT_UNAVAILABLE;
  wvrt_storage->wvrt_init_bit_key = NULL;
 }
}

// Stage the once-evaluated native predicate only after every fallible initializer precondition completed.
void wvrt_c_storage_stage_init_bit(wvrt_c_storage *wvrt_storage, const unsigned char *wvrt_key, bool wvrt_set) {
 wvrt_storage->wvrt_init_bit_key = wvrt_key;
 wvrt_storage->wvrt_init_bit = wvrt_set ? WVRT_INIT_BIT_PENDING_SET : WVRT_INIT_BIT_PENDING_CLEAR;
}

// Only the matching predicate of this active original resource may suppress a selected access obligation.
bool wvrt_c_storage_init_bit_set(wvrt_c_storage *wvrt_storage, const unsigned char *wvrt_key,
 int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
 wvrt_c_storage_access(wvrt_storage, 0, wvrt_file, wvrt_start, wvrt_end);
 return wvrt_storage->wvrt_init_bit == WVRT_INIT_BIT_READY_SET &&
  wvrt_storage->wvrt_init_bit_key != NULL && wvrt_key != NULL &&
  wvrt_storage->wvrt_init_bit_key == wvrt_key;
}

// Validate an original initializer capture without changing native contents or lifecycle state.
void wvrt_c_storage_init_check(const wvrt_c_storage *wvrt_storage,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	wvrt_c_storage_require_state(wvrt_storage, 1, wvrt_file, wvrt_start, wvrt_end);
}

// Prepare an already validated initializer immediately before native entry; this phase cannot fail.
void wvrt_c_storage_init_prepare(wvrt_c_storage *wvrt_storage) {
 // An unmarked or retried initializer cannot inherit any previous predicate evidence.
 wvrt_c_storage_invalidate_init_bit(wvrt_storage);
	// Restore only the declared byte-tail count, including after a failed sizing attempt.
	if (wvrt_storage->tail_layout == WVRT_MEMBER_TAIL) {
		uint32_t wvrt_count = (uint32_t)wvrt_storage->wvrt_tail_capacity;
		memcpy((unsigned char *)wvrt_storage->wvrt_data + wvrt_storage->wvrt_count_offset,
			&wvrt_count, sizeof wvrt_count);
	}
}

// Validate the native lifetime and any byte tail independently of the current hold.
static void wvrt_c_storage_validate(wvrt_c_storage *owner, int32_t file, uint32_t start, uint32_t end) {
	wvrt_c_storage_require_state(owner, 0, file, start, end);
	// A byte-tail owner still needs a report that fits its allocation.
	if (owner->tail_layout == WVRT_MEMBER_TAIL) {
		(void)wvrt_c_storage_checked_tail_count(owner, file, start, end);
	}
}

// Release is legal only after the caller has ended any outstanding acquisition.
void wvrt_c_storage_consume(wvrt_c_storage *owner, int32_t file, uint32_t start, uint32_t end) {
	wvrt_c_storage_validate(owner, file, start, end);
	if (owner->hold == WVRT_HELD) wvrt_trap_at_span(file, start, end, "cannot destroy held C storage");
}

// Block a second acquisition before a potentially blocking native operation.
void wvrt_c_storage_idle(wvrt_c_storage *owner, int32_t file, uint32_t start, uint32_t end) {
	wvrt_c_storage_access(owner, 0, file, start, end);
	if (owner->hold != WVRT_IDLE) wvrt_trap_at_span(file, start, end, "C storage already held");
	owner->hold_file = file;
	owner->hold_start = start;
	owner->hold_end = end;
}

// Operations requiring a hold borrow the same initialized allocation.
void wvrt_c_storage_held(wvrt_c_storage *owner, int32_t file, uint32_t start, uint32_t end) {
	wvrt_c_storage_access(owner, 0, file, start, end);
	if (owner->hold != WVRT_HELD) wvrt_trap_at_span(file, start, end, "C storage not held");
}

// Only a matching native status establishes a hold, including a declared recovery result.
void wvrt_c_storage_acquired(wvrt_c_storage *owner, _Bool unmatched) {
	if (!unmatched) owner->hold = WVRT_HELD;
}

// A failed release keeps its obligation unless the bridge explicitly declares loss of the hold.
void wvrt_c_storage_released(wvrt_c_storage *owner, _Bool unmatched) {
	if (!unmatched) owner->hold = WVRT_IDLE;
}

// Report the original acquisition when implicit cleanup reaches a still held object.
static void wvrt_c_storage_require_idle(const wvrt_c_storage *owner) {
	// No native destruction or deallocation may happen after a missing release.
	if (owner != NULL && owner->hold == WVRT_HELD) {
		wvrt_trap_at_span(owner->hold_file, owner->hold_start, owner->hold_end, "cannot drop held C storage");
	}
}

// Preserve the runtime access API for callers that request validation and preparation together.
void wvrt_c_storage_access(wvrt_c_storage *owner, _Bool initializing,
	int32_t file, uint32_t start, uint32_t end) {
	// A fresh initializer may retry an inactive result without reading its previous contents.
	if (initializing) {
		wvrt_c_storage_init_check(owner, file, start, end);
		if (owner->tail_layout == WVRT_MEMBER_TAIL) wvrt_c_storage_init_prepare(owner);
		return;
	}
	wvrt_c_storage_validate(owner, file, start, end);
	// Neither a field view nor a normal native borrow may observe a cleanup-only result.
	if (owner->wvrt_result == WVRT_VECTOR_CLEANUP_ONLY) {
		wvrt_trap_at_span(file, start, end, "unreadable C vector result");
	}
}

// Permit a declared read-only consumer only after an initializer has actually returned.
void wvrt_c_storage_init_read_access(const wvrt_c_storage *wvrt_storage,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	// Missing or retired storage retains the ordinary presence guard.
	if (wvrt_storage == NULL) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "missing C storage");
	}
	// Completion grants diagnostic access, never activation or a destructor obligation.
	if (!wvrt_storage->wvrt_init_completed) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "C storage initialization has not completed");
	}
}

// A proved prepared consumer still checks that its captured original storage is present.
void wvrt_c_storage_prepared_read_access(const wvrt_c_storage *wvrt_storage,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	// This grants no activation, completed-attempt flag, count reset or destructor obligation.
	if (wvrt_storage == NULL) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "missing C storage");
	}
}

// Return the same original native address only after the presence guard has completed.
const void *wvrt_c_storage_prepared_read_data(const wvrt_c_storage *wvrt_storage,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	wvrt_c_storage_prepared_read_access(wvrt_storage, wvrt_file, wvrt_start, wvrt_end);
	return wvrt_storage->wvrt_data;
}

// A constructed cursor may point at a null-backed empty view; it supplies no readable byte then.
void wvrt_c_storage_prepared_member(const void *wvrt_pointer,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	// Preserve runtime null refusal independently of static constructor and lifetime facts.
	if (wvrt_pointer == NULL) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "missing prepared C pointer member");
	}
}

// Load one byte from a successfully initialized, bounded native tail.
uint8_t wvrt_c_storage_tail_at(wvrt_c_storage *wvrt_storage, uint32_t wvrt_index,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	wvrt_c_storage_require_state(wvrt_storage, 0, wvrt_file, wvrt_start, wvrt_end);
	uint32_t wvrt_count = wvrt_c_storage_checked_tail_count(wvrt_storage, wvrt_file, wvrt_start, wvrt_end);
	// Only the valid native length, within the original capacity, admits an index.
	if (wvrt_index >= wvrt_count) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "C byte-tail index out of bounds");
	}
	// Only the readable prefix of the current native allocation is exposed, never the capacity or trailing NUL.
	if (wvrt_storage->tail_layout == WVRT_ALLOCATED_TAIL) {
		return ((const unsigned char *)*(char **)wvrt_storage->wvrt_data)[wvrt_index];
	}
	return ((const unsigned char *)wvrt_storage->wvrt_data)[wvrt_storage->wvrt_tail_offset + (size_t)wvrt_index];
}

// Return the object address after a checked loan or for its active destructor.
void *wvrt_c_storage_data(wvrt_c_storage *wvrt_storage) {
	return wvrt_storage->wvrt_data;
}

// Read a public scalar from the same native allocation only while its owner is active.
const void *wvrt_c_storage_active_data(wvrt_c_storage *wvrt_storage,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	wvrt_c_storage_access(wvrt_storage, 0, wvrt_file, wvrt_start, wvrt_end);
	return wvrt_storage->wvrt_data;
}

// Parent scope cleanup ignores inactive owners and rejects abandoning a hold.
_Bool wvrt_c_storage_active(const wvrt_c_storage *wvrt_storage) {
	wvrt_c_storage_require_idle(wvrt_storage);
	return wvrt_storage != NULL && wvrt_storage->wvrt_active;
}

// A completed native initializer records diagnostic eligibility without changing its activation rule.
void wvrt_c_storage_finish_init(wvrt_c_storage *wvrt_storage, int32_t wvrt_status) {
	wvrt_storage->wvrt_init_completed = 1;
	wvrt_storage->wvrt_active = wvrt_status == 0;
	wvrt_storage->wvrt_result = WVRT_VECTOR_UNTRACKED;
 // Existing successful activation alone may publish the already staged authored predicate.
 if (wvrt_status == 0) {
  // Only an actual pending predicate can become ready under the original success rule.
  switch (wvrt_storage->wvrt_init_bit) {
  case WVRT_INIT_BIT_PENDING_CLEAR: wvrt_storage->wvrt_init_bit = WVRT_INIT_BIT_READY_CLEAR; break;
  case WVRT_INIT_BIT_PENDING_SET: wvrt_storage->wvrt_init_bit = WVRT_INIT_BIT_READY_SET; break;
  default: wvrt_c_storage_invalidate_init_bit(wvrt_storage); break;
  }
 } else {
  wvrt_c_storage_invalidate_init_bit(wvrt_storage);
 }

}

// A capture precedes later argument evaluation. Its flag word may not yet be available.
void wvrt_vector_capture(const wvrt_c_storage *owner, int32_t file, uint32_t start, uint32_t end) {
	if (!owner) wvrt_trap_at_span(file, start, end, "missing C vector storage");
}

// Keep the original reservation independent of fields that a native operation may overwrite.
void wvrt_vector_reserve(wvrt_c_storage *owner, size_t reserved) {
	owner->wvrt_prefix = reserved;
}

// Validate the original flag word and stage the selected transition without touching native data.
void wvrt_vector_check(wvrt_c_storage *owner, int32_t flags, int32_t append, int32_t offset,
	int32_t reuse, int32_t unsupported, int32_t file, uint32_t start, uint32_t end) {
	wvrt_vector_capture(owner, file, start, end);
	if (flags & unsupported) wvrt_trap_at_span(file, start, end, "unsupported C vector flags");
	if ((flags & append) && (flags & reuse)) wvrt_trap_at_span(file, start, end, "conflicting C vector flags");
	wvrt_vector_operation operation = (flags & append) ? WVRT_VECTOR_APPEND :
		(flags & reuse) ? WVRT_VECTOR_REUSE : WVRT_VECTOR_FRESH;
	wvrt_c_storage_require_state(owner, operation == WVRT_VECTOR_FRESH, file, start, end);
	// Only a completed result proves that its native representation can be updated.
	if (operation != WVRT_VECTOR_FRESH && owner->wvrt_result != WVRT_VECTOR_COMPLETE) {
		wvrt_trap_at_span(file, start, end, "C vector update requires a complete result");
	}
	wvrt_vector_layout layout = (flags & offset) ? WVRT_VECTOR_PREFIXED : WVRT_VECTOR_PLAIN;
	// Both updates may release the previous rows using the original offset convention.
	if (operation != WVRT_VECTOR_FRESH && layout != owner->wvrt_layout) {
		wvrt_trap_at_span(file, start, end, "inconsistent C vector offset mode");
	}
	owner->wvrt_operation = operation;
	owner->wvrt_layout = layout;
}

// Restore the exact reserved count after every potentially failing precondition has passed.
size_t wvrt_vector_prepare(wvrt_c_storage *owner) {
	wvrt_c_storage_init_prepare(owner);
	return owner->wvrt_layout == WVRT_VECTOR_PREFIXED ? owner->wvrt_prefix : 0;
}

// A failed append retains the old cleanup obligation. Replacement retires it even on failure.
void wvrt_vector_finish(wvrt_c_storage *owner, int32_t status, bool partial, int32_t activation_status) {
	bool retained = owner->wvrt_operation == WVRT_VECTOR_APPEND;
	wvrt_c_storage_finish_init(owner, (retained || partial) ? 0 : activation_status);
	owner->wvrt_result = !status ? WVRT_VECTOR_COMPLETE :
		partial ? WVRT_VECTOR_PARTIAL : WVRT_VECTOR_CLEANUP_ONLY;
}

// Ordinary vector owners retain their declared field. Checked updates also prove the reserved prefix.
size_t wvrt_vector_offset(const wvrt_c_storage *owner, size_t offset, int32_t file, uint32_t start, uint32_t end) {
	if (owner->wvrt_result == WVRT_VECTOR_UNTRACKED) return offset;
	size_t expected = owner->wvrt_layout == WVRT_VECTOR_PREFIXED ? owner->wvrt_prefix : 0;
	if (offset != expected) wvrt_trap_at_span(file, start, end, "invalid C vector offset");
	return expected;
}

// Release the wrapper and its backing allocation after any required C destructor.
void wvrt_c_storage_free(wvrt_c_storage *wvrt_storage) {
	wvrt_c_storage_require_idle(wvrt_storage);
	if (wvrt_storage == NULL) { return; }
	int wvrt_error = errno;
	// Even a failed line read may have allocated or replaced this pointer.
	if (wvrt_storage->tail_layout == WVRT_ALLOCATED_TAIL) free(*(char **)wvrt_storage->wvrt_data);
	free(wvrt_storage->wvrt_data);
	free(wvrt_storage);
	errno = wvrt_error;
}

// Return failure to callers that must release foreign storage before reporting an allocation trap.
wvrt_array *wvrt_array_try_new(uint32_t wvrtlength, size_t wvrtelement_size,
	size_t wvrtelement_alignment) {
	/* Keep an aligned, non-null address even for empty arrays and slices. */
	size_t wvrt_count = wvrtlength == 0 ? 1 : (size_t)wvrtlength;
	if (wvrtelement_size == 0 || wvrt_count > SIZE_MAX / wvrtelement_size) { return NULL; }
	wvrt_array *wvrt_buffer = malloc(sizeof *wvrt_buffer);
	if (wvrt_buffer == NULL) { return NULL; }
	wvrt_buffer->wvrt_items = wvrt_calloc(wvrt_count, wvrtelement_size, wvrtelement_alignment);
	// The descriptor owns no backing storage yet, so release it before returning failure.
	if (wvrt_buffer->wvrt_items == NULL) {
		free(wvrt_buffer);
		return NULL;
	}
	wvrt_buffer->wvrt_length = wvrtlength;
	wvrt_buffer->wvrt_capacity = (uint32_t)wvrt_count;
	wvrt_buffer->wvrt_spare = 0;
	wvrt_buffer->wvrt_element_size = wvrtelement_size;
	wvrt_buffer->wvrt_element_alignment = wvrtelement_alignment;
	wvrt_buffer->wvrt_drop_element = NULL;
	return wvrt_buffer;
}

// Allocate zero-initialized elements using their actual C size and alignment.
wvrt_array *wvrt_array_new(uint32_t wvrtlength, size_t wvrtelement_size,
	size_t wvrtelement_alignment, wvrt_location wvrtsite) {
	size_t wvrt_count = wvrtlength == 0 ? 1 : (size_t)wvrtlength;
	// Reject an unrepresentable backing size before requesting storage.
	if (wvrtelement_size == 0 || wvrt_count > SIZE_MAX / wvrtelement_size) {
		wvrt_trap(wvrtsite, "array allocation size overflow");
	}
	wvrt_array *wvrt_result = wvrt_array_try_new(wvrtlength, wvrtelement_size, wvrtelement_alignment);
	if (wvrt_result == NULL) { wvrt_trap(wvrtsite, "could not allocate array"); }
	return wvrt_result;
}

// Allocate zero-initialized elements using their native layout and original Wove span.
wvrt_array *wvrt_array_new_at_span(uint32_t wvrtlength, size_t wvrtelement_size, size_t wvrtelement_alignment,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	size_t wvrt_count = wvrtlength == 0 ? 1 : (size_t)wvrtlength;
	// Reject an unrepresentable backing size before requesting storage.
	if (wvrtelement_size == 0 || wvrt_count > SIZE_MAX / wvrtelement_size) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "array allocation size overflow");
	}
	wvrt_array *wvrt_result = wvrt_array_try_new(wvrtlength, wvrtelement_size, wvrtelement_alignment);
	if (wvrt_result == NULL) { wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "could not allocate array"); }
	return wvrt_result;
}

// Supply the native byte layout for the existing Stage 2 byte allocation ABI.
wvrt_array *wvrt_array_new_u8_at_span(uint32_t wvrtlength, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	return wvrt_array_new_at_span(wvrtlength, sizeof(uint8_t), _Alignof(uint8_t), wvrtfile, wvrtstart, wvrtend);
}

// Release the allocation stored in one owning row slot, including an empty slot.
static void wvrt_drop_row(void *wvrt_slot) {
	wvrt_array_drop(*(wvrt_array **)wvrt_slot);
}

// Initialize owned row slots and their recursive cleanup after a successful allocation.
static wvrt_array *wvrt_prepare_rows(wvrt_array *rows) {
	if (rows == NULL) { return NULL; }
	wvrt_array **items = rows->wvrt_items;
	// Give each slot a typed null pointer before any replacement or cleanup.
	for (uint32_t index = 0; index < rows->wvrt_length; ++index) {
		items[index] = NULL;
	}
	rows->wvrt_drop_element = wvrt_drop_row;
	return rows;
}

// Allocate initialized pointer slots and register their recursive cleanup.
wvrt_array *wvrt_array_new_rows_at_span(uint32_t wvrtlength, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	return wvrt_prepare_rows(wvrt_array_new_at_span(wvrtlength, sizeof(wvrt_array *), _Alignof(wvrt_array *),
		wvrtfile, wvrtstart, wvrtend));
}

// A missing row slot has no byte allocation to lend or transfer.
static wvrt_array *wvrt_array_live_row(wvrt_array *const *wvrtitems, size_t wvrtindex,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrt_array *wvrt_row = wvrtitems[wvrtindex];
	if (wvrt_row == NULL) { wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "uninitialized byte row"); }
	return wvrt_row;
}

// Lend an initialized row without transferring its owner.
wvrt_slice wvrt_array_borrow_row_at_span(wvrt_slice wvrtrows, uint32_t wvrtindex,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	size_t wvrt_offset = wvrt_slice_offset_at_span(wvrtrows.wvrt_length, wvrtindex, wvrtfile, wvrtstart, wvrtend);
	wvrt_array *const *wvrt_items = wvrtrows.wvrt_items;
	return wvrt_array_borrow_shared(wvrt_array_live_row(wvrt_items, wvrt_offset, wvrtfile, wvrtstart, wvrtend));
}

// Select the backing descriptor owned by a populated slot without transferring it.
wvrt_array *wvrt_array_row_owner_at_span(wvrt_array *rows, uint32_t index,
	int32_t file, uint32_t start, uint32_t end) {
	size_t offset = wvrt_slice_offset_at_span(rows->wvrt_length, index, file, start, end);
	return wvrt_array_live_row(rows->wvrt_items, offset, file, start, end);
}

// Transfer one fresh or moved row and retire the owner that previously occupied the slot.
void wvrt_array_store_row_at_span(wvrt_mut_slice wvrtrows, uint32_t wvrtindex, wvrt_array *wvrtrow,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	size_t wvrt_offset = wvrt_slice_offset_at_span(wvrtrows.wvrt_length, wvrtindex, wvrtfile, wvrtstart, wvrtend);
	wvrt_array **wvrt_items = wvrtrows.wvrt_items;
	wvrt_array_drop(wvrt_items[wvrt_offset]);
	wvrt_items[wvrt_offset] = wvrtrow;
}

// Allocate inactive record slots and register their exact recursive cleanup.
wvrt_array *wvrt_array_new_owned_at_span(uint32_t length, size_t size, size_t alignment,
	void (*drop)(void *), int32_t file, uint32_t start, uint32_t end) {
	wvrt_array *owner = wvrt_array_new_at_span(length, size, alignment, file, start, end);
	owner->wvrt_drop_element = drop;
	return owner;
}

// Reject access to an inline owner that has already moved out of its slot.
void wvrt_inline_slot_require(bool live, int32_t file, uint32_t start, uint32_t end) {
	if (!live) { wvrt_trap_at_span(file, start, end, "uninitialized fixed array element"); }
}

// An unfilled slot has no record to lend or transfer.
static const void *wvrt_array_live_slot(const void *items, size_t offset, size_t stride,
	int32_t file, uint32_t start, uint32_t end) {
	const unsigned char *slot = (const unsigned char *)items + offset * stride;
	if (!*(const bool *)slot) { wvrt_trap_at_span(file, start, end, "uninitialized array element"); }
	return slot;
}

// Lend a populated record slot through a shared view.
const void *wvrt_array_borrow_owned_at_span(wvrt_slice view, uint32_t index,
	int32_t file, uint32_t start, uint32_t end) {
	size_t offset = wvrt_slice_offset_at_span(view.wvrt_length, index, file, start, end);
	return wvrt_array_live_slot(view.wvrt_items, offset, view.wvrt_element_size, file, start, end);
}

// Reuse the presence check and keep the permission carried by the original mutable view.
void *wvrt_array_borrow_mut_owned_at_span(wvrt_mut_slice view, uint32_t index,
	int32_t file, uint32_t start, uint32_t end) {
	return (void *)wvrt_array_borrow_owned_at_span(wvrt_share_mut_slice(view), index, file, start, end);
}

// Retire the previous owner before installing the captured replacement.
void wvrt_array_store_owned_at_span(wvrt_mut_slice view, uint32_t index, void *slot,
	void (*drop)(void *), int32_t file, uint32_t start, uint32_t end) {
	if (index >= view.wvrt_length) { drop(slot); }
	size_t offset = wvrt_slice_offset_at_span(view.wvrt_length, index, file, start, end);
	unsigned char *destination = (unsigned char *)view.wvrt_items + offset * view.wvrt_element_size;
	drop(destination);
	memcpy(destination, slot, view.wvrt_element_size);
}

// Transfer one live slot without destroying it, allocating storage, or changing any other index.
void wvrt_array_replace_owned_at_span(wvrt_mut_slice view, uint32_t index, void *incoming,
	void *previous, void (*drop)(void *), int32_t file, uint32_t start, uint32_t end) {
	if (index >= view.wvrt_length) { drop(incoming); }
	size_t offset = wvrt_slice_offset_at_span(view.wvrt_length, index, file, start, end);
	unsigned char *destination = (unsigned char *)view.wvrt_items + offset * view.wvrt_element_size;
	if (!*(const bool *)destination) { drop(incoming); }
	wvrt_array_live_slot(view.wvrt_items, offset, view.wvrt_element_size, file, start, end);
	memcpy(previous, destination, view.wvrt_element_size);
	memcpy(destination, incoming, view.wvrt_element_size);
}

// Copyable elements already have an initialized value throughout the live descriptor extent.
void wvrt_array_replace_value_at_span(wvrt_mut_slice view, uint32_t index, const void *incoming,
	void *previous, int32_t file, uint32_t start, uint32_t end) {
	size_t offset = wvrt_slice_offset_at_span(view.wvrt_length, index, file, start, end);
	unsigned char *destination = (unsigned char *)view.wvrt_items + offset * view.wvrt_element_size;
	memcpy(previous, destination, view.wvrt_element_size);
	memcpy(destination, incoming, view.wvrt_element_size);
}

// A byte-row exchange preserves its non-null old descriptor and transfers the captured new owner.
wvrt_array *wvrt_array_replace_row_at_span(wvrt_mut_slice view, uint32_t index, wvrt_array *incoming,
	int32_t file, uint32_t start, uint32_t end) {
	if (index >= view.wvrt_length) { wvrt_array_drop(incoming); }
	size_t offset = wvrt_slice_offset_at_span(view.wvrt_length, index, file, start, end);
	wvrt_array **items = view.wvrt_items;
	if (items[offset] == NULL) { wvrt_array_drop(incoming); }
	wvrt_array *previous = wvrt_array_live_row(items, offset, file, start, end);
	items[offset] = incoming;
	return previous;
}

// Copy measured native bytes into an independent owner, including an empty payload.
static wvrt_array *wvrt_try_copy_bytes(const char *wvrttext, size_t wvrtlength) {
	if (wvrtlength > UINT32_MAX) { return NULL; }
	wvrt_array *wvrt_result = wvrt_array_try_new((uint32_t)wvrtlength, sizeof(uint8_t), _Alignof(uint8_t));
	if (wvrt_result != NULL && wvrtlength != 0) { memcpy(wvrt_result->wvrt_items, wvrttext, wvrtlength); }
	return wvrt_result;
}

// Measure a null-terminated native string before copying it.
static wvrt_array *wvrt_try_copy_cstr(const char *wvrttext) {
	return wvrt_try_copy_bytes(wvrttext, strlen(wvrttext));
}

// Report snapshot failure after releasing owned native storage, or restore the call's errno.
static wvrt_array *wvrt_finish_cstr_snapshot(wvrt_array *wvrtresult, int wvrtsaved_errno,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	if (wvrtresult == NULL) { wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "could not snapshot C string"); }
	errno = wvrtsaved_errno;
	return wvrtresult;
}

// Copy a borrowed result while its C backing remains live.
wvrt_array *wvrt_snapshot_borrowed_cstr_at_span(const char *wvrttext,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	if (wvrttext == NULL) { return NULL; }
	const int wvrt_saved_errno = errno;
	wvrt_array *wvrt_result = wvrt_try_copy_cstr(wvrttext);
	return wvrt_finish_cstr_snapshot(wvrt_result, wvrt_saved_errno, wvrtfile, wvrtstart, wvrtend);
}

// Copy through the first listed stop byte while the caller keeps all native backing stable.
wvrt_array *wvrt_snapshot_bytes_at_span(const char *wvrt_source, const uint8_t *wvrt_terminators,
	size_t wvrt_count, size_t wvrt_bound, bool wvrt_bounded,
	int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	if (wvrt_source == NULL) { return NULL; }
	const int wvrt_saved_errno = errno;
	size_t wvrt_length = 0;
	// Check bounds and descriptor sizing before reading any source byte, including at bound zero.
	for (;;) {
		// A bound certifies no readability beyond its last byte, even if no sentinel was found.
		if (wvrt_bounded && wvrt_length >= wvrt_bound) {
			wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "unterminated C byte snapshot within bound");
		}
		// The matched byte is included and the complete result must fit a u32 descriptor.
		if (wvrt_length >= UINT32_MAX) {
			wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "C byte snapshot is too long");
		}
		const uint8_t wvrt_byte = ((const unsigned char *)wvrt_source)[wvrt_length++];
		bool wvrt_terminal = false;
		// Native char signedness does not change the copied bits or unsigned sentinel comparison.
		for (size_t wvrt_index = 0; wvrt_index < wvrt_count; ++wvrt_index) {
			if (wvrt_byte == wvrt_terminators[wvrt_index]) { wvrt_terminal = true; break; }
		}
		if (wvrt_terminal) { break; }
	}
	wvrt_array *wvrt_result = wvrt_try_copy_bytes(wvrt_source, wvrt_length);
	// Allocation failure remains distinct from a null native result and never yields partial data.
	if (wvrt_result == NULL) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "could not snapshot C bytes");
	}
	errno = wvrt_saved_errno;
	return wvrt_result;
}

// A named dimension keeps its original integer width until the shared checked conversion.
uint32_t wvrt_snapshot_extent_at_span(int64_t extent, int32_t file, uint32_t start, uint32_t end) {
	// Conversion failures cannot become valid dimensions through narrowing.
	if (extent < 0 || extent > UINT32_MAX) {
		wvrt_trap_at_span(file, start, end, "invalid packed C string snapshot dimension");
	}
	return (uint32_t)extent;
}

// Read one complete row without touching a byte at or beyond the readable aggregate limit.
static size_t wvrt_packed_row_end(const char *source, size_t offset, size_t limit,
	int32_t file, uint32_t start, uint32_t end) {
	// The limit includes a possible NUL and is checked before every byte access.
	for (;;) {
		// Exhaustion is diagnosed before dereferencing the next byte.
		if (offset >= limit) {
			wvrt_trap_at_span(file, start, end, "unterminated packed C string snapshot within limit");
		}
		if (((const unsigned char *)source)[offset++] == 0) { return offset; }
	}
}

// Copy exactly the promised rows, preserving empty entries and independent byte ownership.
wvrt_array *wvrt_snapshot_packed_cstrs_at_span(const char *source, uint32_t count, uint32_t bound,
	bool bounded, int32_t file, uint32_t start, uint32_t end) {
	if (source == NULL) { return NULL; }
	const int saved_errno = errno;
	const size_t limit = bounded ? (size_t)bound : (size_t)UINT32_MAX;
	size_t length = 0;
	// Descriptor table sizing must fit before inspecting any promised source rows.
	if ((uintmax_t)count > SIZE_MAX / sizeof(wvrt_array *)) {
		wvrt_trap_at_span(file, start, end, "packed C string snapshot table is too large");
	}
	// Validate all terminators and aggregate source addressing before allocating an owned prefix.
	for (uint32_t index = 0; index < count; ++index) {
		length = wvrt_packed_row_end(source, length, limit, file, start, end);
	}
	wvrt_array *rows = wvrt_prepare_rows(wvrt_array_try_new(count, sizeof(wvrt_array *), _Alignof(wvrt_array *)));
	// No prefix exists if either table allocation failed.
	if (rows == NULL) {
		wvrt_trap_at_span(file, start, end, "could not snapshot packed C string table");
	}
	wvrt_array **items = rows->wvrt_items;
	size_t offset = 0;
	// Backing remains stable through this complete second pass and all allocations/copies.
	for (uint32_t index = 0; index < count; ++index) {
		const size_t next = wvrt_packed_row_end(source, offset, length, file, start, end);
		wvrt_array *row = wvrt_try_copy_bytes(source + offset, next - offset - 1);
		// Every unfilled slot is a typed null; recursive dropping releases the complete owned prefix.
		if (row == NULL) {
			wvrt_array_drop(rows);
			wvrt_trap_at_span(file, start, end, "could not snapshot packed C string row");
		}
		items[index] = row;
		offset = next;
	}
	errno = saved_errno;
	return rows;
}

// Copy a native record string or give an absent field empty owned backing.
wvrt_array *wvrt_snapshot_record_cstr_at_span(const char *wvrttext, bool wvrtrequired,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// Reject a malformed required field before filling a Wove owner slot.
	if (wvrttext == NULL && wvrtrequired) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "missing required C record string");
	}
	return wvrt_snapshot_borrowed_cstr_at_span(wvrttext != NULL ? wvrttext : "", wvrtfile, wvrtstart, wvrtend);
}

// Scan only through the first terminator or the declared inline field capacity.
wvrt_array *wvrt_snapshot_bounded_cstr_at_span(const char *wvrttext, size_t wvrtcapacity,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	const int wvrt_saved_errno = errno;
	size_t wvrt_length = 0;
	// Test the bound before inspecting the next byte.
	while (wvrt_length < wvrtcapacity && wvrttext[wvrt_length] != '\0') {
		++wvrt_length;
	}
	// A full field without a terminator cannot supply a C string.
	if (wvrt_length == wvrtcapacity) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "unterminated C snapshot field");
	}
	wvrt_array *wvrt_result = wvrt_try_copy_bytes(wvrttext, wvrt_length);
	return wvrt_finish_cstr_snapshot(wvrt_result, wvrt_saved_errno, wvrtfile, wvrtstart, wvrtend);
}

// Use the already measured native byte extent without indexing the nominal field array.
wvrt_array *wvrt_snapshot_extended_cstr_at_span(const void *record, uintmax_t extent,
	size_t field_offset, size_t extent_end, int32_t wvrt_file, uint32_t wvrt_start, uint32_t wvrt_end) {
	const size_t size = (size_t)extent;
	// The extent must fit its addressable type and contain both the extent field and the start of the text.
	if (extent > UINT32_MAX || (uintmax_t)size != extent || size < extent_end || size <= field_offset) {
		wvrt_trap_at_span(wvrt_file, wvrt_start, wvrt_end, "invalid C snapshot record extent");
	}
	const char *text = (const char *)record + field_offset;
	return wvrt_snapshot_bounded_cstr_at_span(text, size - field_offset, wvrt_file, wvrt_start, wvrt_end);
}

// Copy the native text before invoking its release, including on copy failure.
static wvrt_array *wvrt_snapshot_cstr(char *wvrttext, void (*wvrtrelease)(void *),
	void (*wvrtchars_release)(char *), int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	if (wvrttext == NULL) { return NULL; }
	const int wvrt_saved_errno = errno;
	wvrt_array *wvrt_result = wvrt_try_copy_cstr(wvrttext);
	// The checked bridge selects the matching release signature without a cast.
	if (wvrtrelease != NULL) { wvrtrelease(wvrttext); }
	else { wvrtchars_release(wvrttext); }
	return wvrt_finish_cstr_snapshot(wvrt_result, wvrt_saved_errno, wvrtfile, wvrtstart, wvrtend);
}

// Accept the standard free signature for an allocating C string.
wvrt_array *wvrt_snapshot_cstr_at_span(char *wvrttext, void (*wvrtrelease)(void *),
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	return wvrt_snapshot_cstr(wvrttext, wvrtrelease, NULL, wvrtfile, wvrtstart, wvrtend);
}

// Accept a release function that takes the exact mutable character pointer.
wvrt_array *wvrt_snapshot_chars_at_span(char *wvrttext, void (*wvrtrelease)(char *),
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	return wvrt_snapshot_cstr(wvrttext, NULL, wvrtrelease, wvrtfile, wvrtstart, wvrtend);
}

// Darwin may place native group member pointers at byte-aligned addresses.
static char *wvrt_cstr_table_item(char *const *wvrttable, size_t wvrtindex) {
	char *wvrt_item;
	memcpy(&wvrt_item, (const unsigned char *)wvrttable + wvrtindex * sizeof(wvrt_item), sizeof(wvrt_item));
	return wvrt_item;
}

// Build an independent row owner for each element of the borrowed, terminated native table.
wvrt_array *wvrt_snapshot_cstrs_at_span(char *const *wvrttable, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	const int wvrt_saved_errno = errno;
	uint32_t wvrt_count = 0;
	// A missing table represents an empty Wove vector.
	while (wvrttable != NULL) {
		// Check byte addressing before reading the next pointer representation.
		if ((size_t)wvrt_count > (SIZE_MAX - sizeof(char *)) / sizeof(char *)) {
			wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "C string snapshot vector is too long");
		}
		if (wvrt_cstr_table_item(wvrttable, (size_t)wvrt_count) == NULL) { break; }
		// Keep row counts representable by Wove's array descriptor.
		if (wvrt_count == UINT32_MAX) {
			wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "C string snapshot vector is too long");
		}
		++wvrt_count;
	}
	wvrt_array *wvrt_rows = wvrt_array_new_rows_at_span(wvrt_count, wvrtfile, wvrtstart, wvrtend);
	wvrt_array **wvrt_items = wvrt_rows->wvrt_items;
	// Leave a safely droppable prefix if a row cannot be copied.
	for (uint32_t wvrt_i = 0; wvrt_i < wvrt_count; ++wvrt_i) {
		wvrt_array *wvrt_row = wvrt_try_copy_cstr(wvrt_cstr_table_item(wvrttable, (size_t)wvrt_i));
		// Only the Wove prefix is owned and must be released on failure.
		if (wvrt_row == NULL) {
			wvrt_array_drop(wvrt_rows);
			wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "could not snapshot C string vector row");
		}
		wvrt_items[wvrt_i] = wvrt_row;
	}
	errno = wvrt_saved_errno;
	return wvrt_rows;
}

// Check an already-computed presence bit using the shared optional failure policy.
void wvrt_optional_require_present_at_span(bool present, int32_t file, uint32_t start, uint32_t end) {
	// An absent payload reports its original unwrap span before any value is returned.
	if (!present) { wvrt_trap_at_span(file, start, end, "optional value is absent"); }
}

// Extract the same Wove allocation after checking a snapshot's presence.
wvrt_array *wvrt_require_array_at_span(wvrt_array *wvrtvalue, int32_t wvrtfile,
	uint32_t wvrtstart, uint32_t wvrtend) {
	if (wvrtvalue == NULL) { wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "missing optional array"); }
	return wvrtvalue;
}

// Return the present native record address without taking ownership.
const void *wvrt_require_borrow_at_span(const void *wvrtvalue, int32_t wvrtfile,
	uint32_t wvrtstart, uint32_t wvrtend) {
	if (wvrtvalue == NULL) { wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "missing optional borrowed record"); }
	return wvrtvalue;
}

// Retire exactly the active owners in an element range.
static void wvrt_array_drop_range(wvrt_array *wvrtbuffer, uint32_t wvrtstart, uint32_t wvrtend) {
	if (wvrtbuffer->wvrt_drop_element == NULL) { return; }
	// Use the array's element stride and destructor for nested or native owners.
	for (uint32_t wvrt_i = wvrtstart; wvrt_i < wvrtend; ++wvrt_i) {
		wvrtbuffer->wvrt_drop_element((unsigned char *)wvrtbuffer->wvrt_items +
			(size_t)wvrt_i * wvrtbuffer->wvrt_element_size);
	}
}

// Access an array field only at an offset supplied by the concrete compiler-generated adapter.
static wvrt_array *wvrt_exchange_field(const void *value, size_t offset) {
	wvrt_array *array;
	memcpy(&array, (const unsigned char *)value + offset, sizeof array);
	return array;
}

// Release a prepared prefix on allocation failure, or the complete retained value at retirement.
void wvrt_exchange_drop(wvrt_exchange *owner, const size_t *fields, size_t count) {
	while (count) wvrt_array_drop(wvrt_exchange_field(owner->storage, fields[--count]));
	free(owner->storage);
	*owner = (wvrt_exchange){0};
}

// Create the replacement before transferring any array. A failed preparation never mutates source.
bool wvrt_exchange_prepare(wvrt_exchange *owner, const void *source, size_t size,
		const size_t *fields, size_t count) {
	owner->storage = malloc(size);
	if (!owner->storage) return false;
	memcpy(owner->storage, source, size);
	// Only the initialized prefix belongs to the new storage until every allocation succeeds.
	for (size_t i = 0; i < count; ++i) {
		wvrt_array *old = wvrt_exchange_field(source, fields[i]);
		wvrt_array *empty = old ? wvrt_array_try_new(0, old->wvrt_element_size, old->wvrt_element_alignment) : NULL;
		// The outstanding suffix is still owned by the original caller.
		if (!empty) {
			wvrt_exchange_drop(owner, fields, i);
			return false;
		}
		empty->wvrt_drop_element = old->wvrt_drop_element;
		memcpy((unsigned char *)owner->storage + fields[i], &empty, sizeof empty);
	}
	return true;
}

// Release each owned element before its containing storage and descriptor.
void wvrt_array_drop(wvrt_array *wvrtbuffer) {
	if (wvrtbuffer == NULL) { return; }
	wvrt_array_drop_range(wvrtbuffer, 0, wvrtbuffer->wvrt_length);
	free(wvrtbuffer->wvrt_items);
	free(wvrtbuffer);
}

WVRT_DECLARE_RECORD_WORKERS()

// Copy a record into transport without touching the caller's original value on failure.
static wvrt_array *wvrt_worker_try_pack(const void *value, size_t size, size_t alignment) {
	wvrt_array *box = wvrt_array_try_new(1, size, alignment);
	if (box != NULL) { memcpy(box->wvrt_items, value, size); }
	return box;
}

// A blocking batch must defer its allocation trap until all context readers have returned.
wvrt_array *wvrt_worker_try_pack_value(void *value, size_t size, size_t alignment, void (*drop)(void *)) {
	wvrt_array *box = wvrt_worker_try_pack(value, size, alignment);
	// Dispose the captured value once before returning boxing failure to the draining coordinator.
	if (box == NULL) {
		if (drop != NULL) { drop(value); }
		return NULL;
	}
	box->wvrt_drop_element = drop;
	return box;
}

// Take responsibility for the value even when allocating its one-slot transport fails.
wvrt_array *wvrt_worker_pack_at_span(void *value, size_t size, size_t alignment,
	void (*drop)(void *), int32_t file, uint32_t start, uint32_t end) {
	wvrt_array *box = wvrt_worker_try_pack(value, size, alignment);
	// The caller transferred ownership before invoking this helper.
	if (box == NULL) {
		if (drop != NULL) { drop(value); }
		wvrt_trap_at_span(file, start, end, "could not allocate worker record");
	}
	box->wvrt_drop_element = drop;
	return box;
}

// Move the sole live element out before releasing the transport.
void wvrt_worker_unpack(wvrt_array *box, void *value) {
	memcpy(value, box->wvrt_items, box->wvrt_element_size);
	box->wvrt_length = 0;
	wvrt_array_drop(box);
}

typedef struct {
	wvrt_array *(*array)(wvrt_array *);
	wvrt_record_worker record;
	wvrt_context_worker context_handler;
	const void *context;
} WvrtWorkerEntry;

typedef struct {
	int32_t file;
	uint32_t start;
	uint32_t end;
} WvrtWorkerSite;

// A successful launch transfers the input to its handler until normal Wove return.
#ifdef WVRT_POSIX_WORKERS
struct wvrt_worker_receipt {
	WvrtWorkerEntry handler;
	wvrt_array *job;
	wvrt_array *result;
	atomic_bool done;
	pthread_t thread;
	WvrtWorkerSite origin;
	WvrtWorkerPool *pool;
};

// Publish the last frame access on both normal return and native thread exit.
static void wvrt_worker_done(void *context) {
	wvrt_worker_receipt *worker = context;
	atomic_store_explicit(&worker->done, true, memory_order_release);
}

// Invoke either handler ABI and pass the launch site to record adapters that pack a result.
static wvrt_array *wvrt_worker_invoke(wvrt_worker_receipt *worker) {
	if (worker->handler.context_handler != NULL) {
		WvrtWorkerSite site = worker->origin;
		return worker->handler.context_handler(worker->handler.context, worker->job,
			site.file, site.start, site.end);
	}
	if (worker->handler.record == NULL) { return worker->handler.array(worker->job); }
	WvrtWorkerSite site = worker->origin;
	return worker->handler.record(worker->job, site.file, site.start, site.end);
}

// The generated handler consumes the job and returns its owned result by value.
static void *wvrt_worker_run(void *context) {
	wvrt_worker_receipt *worker = context;
	pthread_cleanup_push(wvrt_worker_done, worker);
	worker->result = wvrt_worker_invoke(worker);
	pthread_cleanup_pop(1);
	return NULL;
}

// Drop a completed result when pending native cancellation interrupts delivery.
static void wvrt_worker_cancel_delivery(void *result) {
	wvrt_array_drop(result);
}

// Exclude cancellation while joining or losing the only pointer to a live worker.
static int wvrt_worker_protect(WvrtWorkerSite site, wvrt_array *job) {
	int previous;
	// A joined launch still owns its job here. A submitted receipt has no input to drop.
	if (pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &previous) != 0) {
		wvrt_array_drop(job);
		wvrt_trap_at_span(site.file, site.start, site.end, "could not protect joined worker");
	}
	return previous;
}

// The producer owns admission and shutdown. A permit or receipt keeps one reference to the state.
struct WvrtWorkerPool {
	pthread_mutex_t lock;
	pthread_cond_t available;
	pthread_cond_t completed;
	pthread_cond_t admission;
	pthread_t *threads;
	wvrt_worker_receipt **queue;
	size_t started;
	size_t thread_slots;
	size_t thread_limit;
	size_t capacity;
	size_t queue_limit;
	size_t first;
	size_t waiting;
	size_t reserved;
	size_t running;
	size_t references;
	bool lazy;
	bool accepting;
	bool stopping;
};

static const wvrt_location wvrt_pool_site = {"<worker pool>", 1, 1};

// Report failed synchronization before operating on state that may no longer be locked.
static void wvrt_pool_check(int error, const char *message) {
	if (error != 0) { wvrt_trap(wvrt_pool_site, message); }
}

// Drain and retirement may join threads while their ownership transfer is still in progress.
static int wvrt_pool_disable_cancellation(void) {
	int previous;
	wvrt_pool_check(pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &previous), "could not protect worker pool cleanup");
	return previous;
}

// An abnormal native exit cannot strand a receipt or reduce the pool to zero workers.
static void wvrt_pool_abandoned(void *context) {
	wvrt_worker_receipt *frame = context;
	const WvrtWorkerSite site = frame->origin;
	wvrt_trap_at_span(site.file, site.start, site.end, "pooled worker exited without returning its result");
}

// A job may enter native code. Keep its exit handler active until cancellation is disabled again.
static void wvrt_pool_execute(wvrt_worker_receipt *frame) {
	pthread_cleanup_push(wvrt_pool_abandoned, frame);
	frame->result = wvrt_worker_invoke(frame);
	(void)wvrt_pool_disable_cancellation();
	pthread_cleanup_pop(0);
}

// Dispatch accepted frames until the producer has stopped the queue and every job has started.
static void *wvrt_pool_thread(void *context) {
	WvrtWorkerPool *pool = context;
	(void)wvrt_pool_disable_cancellation();
	wvrt_pool_check(pthread_mutex_lock(&pool->lock), "could not lock worker queue");
	// The queue and the receipt publication predicate use the same mutex.
	for (;;) {
		// A closing pool can exit only after all queued jobs have been taken.
		while (pool->waiting == 0 && !pool->stopping) {
			wvrt_pool_check(pthread_cond_wait(&pool->available, &pool->lock), "could not wait for pool work");
		}
		if (pool->waiting == 0) { break; }
		wvrt_worker_receipt *frame = pool->queue[pool->first];
		pool->first = (pool->first + 1) % pool->capacity;
		--pool->waiting;
		++pool->running;
		wvrt_pool_check(pthread_cond_signal(&pool->admission), "could not signal pool capacity");
		wvrt_pool_check(pthread_mutex_unlock(&pool->lock), "could not unlock worker queue");
		wvrt_pool_execute(frame);
		wvrt_pool_check(pthread_mutex_lock(&pool->lock), "could not publish pooled result");
		--pool->running;
		wvrt_worker_done(frame);
		// Pool-local waiters can be interested in different frames, so each checks its own predicate.
		wvrt_pool_check(pthread_cond_broadcast(&pool->completed), "could not signal pooled result");
	}
	wvrt_pool_check(pthread_mutex_unlock(&pool->lock), "could not unlock stopped worker queue");
	return NULL;
}

// Stop the native workers only once admission has closed and no permit can add another job.
static bool wvrt_pool_stop_locked(WvrtWorkerPool *pool) {
	if (pool->accepting || pool->reserved != 0 || pool->stopping) { return false; }
	pool->stopping = true;
	wvrt_pool_check(pthread_cond_broadcast(&pool->available), "could not wake workers for shutdown");
	return true;
}

// Join every initialized thread without holding the queue lock.
static void wvrt_pool_join(WvrtWorkerPool *pool) {
	// Startup rollback uses the same initialized prefix as graceful shutdown.
	while (pool->started != 0) {
		--pool->started;
		wvrt_pool_check(pthread_join(pool->threads[pool->started], NULL), "could not join pooled worker");
	}
	free(pool->threads);
	pool->threads = NULL;
	free(pool->queue);
	pool->queue = NULL;
}

// A completed receipt can outlive the threads and keeps its completion synchronization live.
static void wvrt_pool_release(WvrtWorkerPool *pool) {
	wvrt_pool_check(pthread_mutex_lock(&pool->lock), "could not lock pool ownership");
	bool last = --pool->references == 0;
	wvrt_pool_check(pthread_mutex_unlock(&pool->lock), "could not unlock pool ownership");
	// The final holder releases the state only after joined shutdown.
	if (last) {
		wvrt_pool_check(pthread_cond_destroy(&pool->admission), "could not release pool admission");
		wvrt_pool_check(pthread_cond_destroy(&pool->completed), "could not release pool completion");
		wvrt_pool_check(pthread_cond_destroy(&pool->available), "could not release pool work signal");
		wvrt_pool_check(pthread_mutex_destroy(&pool->lock), "could not release pool mutex");
		free(pool);
	}
}

// Initialize one owner; eager startup retains its complete initial allocation and rollback.
static WvrtWorkerPool *wvrt_pool_open(uint32_t threads, uint32_t capacity, bool lazy) {
	if (threads == 0 || capacity == 0) { return NULL; }
	WvrtWorkerPool *pool = calloc(1, sizeof *pool);
	if (pool == NULL) { return NULL; }
	// An empty lazy owner reserves no storage proportional to either requested limit.
	if (!lazy) {
		pool->threads = calloc((size_t)threads, sizeof *pool->threads);
		pool->queue = calloc((size_t)capacity, sizeof *pool->queue);
		if (pool->threads == NULL || pool->queue == NULL) { goto wvrt_storage; }
		pool->thread_slots = (size_t)threads;
		pool->capacity = (size_t)capacity;
	}
	if (pthread_mutex_init(&pool->lock, NULL) != 0) { goto wvrt_storage; }
	if (pthread_cond_init(&pool->available, NULL) != 0) { goto wvrt_unlock; }
	if (pthread_cond_init(&pool->completed, NULL) != 0) { goto wvrt_available; }
	if (pthread_cond_init(&pool->admission, NULL) != 0) { goto wvrt_completed; }
	pool->thread_limit = (size_t)threads;
	pool->queue_limit = (size_t)capacity;
	pool->lazy = lazy;
	pool->accepting = true;
	pool->references = 1;
	// Workers see complete shared state before the first one is started.
	while (!lazy && pool->started < (size_t)threads) {
		// A failed start still leaves a valid owner for closing the initialized prefix.
		if (pthread_create(&pool->threads[pool->started], NULL, wvrt_pool_thread, pool) != 0) {
			wvrt_worker_pool_drop(pool);
			return NULL;
		}
		++pool->started;
	}
	return pool;
wvrt_completed:
	(void)pthread_cond_destroy(&pool->completed);
wvrt_available:
	(void)pthread_cond_destroy(&pool->available);
wvrt_unlock:
	(void)pthread_mutex_destroy(&pool->lock);
wvrt_storage:
	free(pool->queue);
	free(pool->threads);
	free(pool);
	return NULL;
}

// Preserve the established signed eager constructor and its invalid-size behavior.
WvrtWorkerPool *wvrt_worker_pool_open(int32_t threads, int32_t capacity) {
	if (threads <= 0 || capacity <= 0) { return NULL; }
	return wvrt_pool_open((uint32_t)threads, (uint32_t)capacity, false);
}

// Publish only an idle owner; the first real reservation starts its first worker.
WvrtWorkerPool *wvrt_worker_pool_open_lazy(uint32_t threads, uint32_t capacity) {
	return wvrt_pool_open(threads, capacity, true);
}

// Grow ring storage for actual outstanding reservations while retaining FIFO order.
static bool wvrt_pool_grow_queue_locked(WvrtWorkerPool *pool, size_t needed) {
	if (needed <= pool->capacity) { return true; }
	if (needed > SIZE_MAX / sizeof *pool->queue) { return false; }
	wvrt_worker_receipt **queue = calloc(needed, sizeof *queue);
	if (queue == NULL) { return false; }
	// Reserved slots have no frame yet; copy only the waiting receipt prefix.
	for (size_t index = 0; index < pool->waiting; ++index) {
		queue[index] = pool->queue[(pool->first + index) % pool->capacity];
	}
	free(pool->queue);
	pool->queue = queue;
	pool->capacity = needed;
	pool->first = 0;
	return true;
}

// Retain idle high-water workers, growing one handle only when actual demand exceeds them.
static bool wvrt_pool_grow_worker_locked(WvrtWorkerPool *pool, size_t pending) {
	size_t room = pool->thread_limit - pool->running;
	size_t needed = pending >= room ? pool->thread_limit : pool->running + pending;
	if (needed <= pool->started) { return true; }
	size_t slots = pool->started + 1;
	// A failed later growth leaves the already-started service capacity usable.
	if (slots > pool->thread_slots) {
		if (slots > SIZE_MAX / sizeof *pool->threads) { return pool->started != 0; }
		pthread_t *threads = calloc(slots, sizeof *threads);
		if (threads == NULL) { return pool->started != 0; }
		// Only initialized native thread handles move; jobs and receipts retain their addresses.
		if (pool->started != 0) {
			memcpy(threads, pool->threads, pool->started * sizeof *threads);
		}
		free(pool->threads);
		pool->threads = threads;
		pool->thread_slots = slots;
	}
	// Workers acquire this same mutex before reading the published pool state.
	if (pthread_create(&pool->threads[pool->started], NULL, wvrt_pool_thread, pool) != 0) {
		return pool->started != 0;
	}
	++pool->started;
	return true;
}

// The locked queue counts waiting frames and unused permits against the same capacity.
static bool wvrt_pool_can_reserve(const WvrtWorkerPool *pool) {
	return pool->accepting &&
		pool->reserved < pool->queue_limit - pool->waiting &&
		pool->references != SIZE_MAX;
}

// Claim a waiting slot and give the new permit its own reference to the pool.
static WvrtWorkerPermit *wvrt_pool_reserve_locked(WvrtWorkerPool *pool) {
	if (!wvrt_pool_can_reserve(pool)) { return NULL; }
	// Resource growth precedes admission, so a failed first start cannot strand a receipt.
	if (pool->lazy) {
		size_t needed = pool->waiting + pool->reserved + 1;
		// Publish no permit until its queue slot and at least one service worker exist.
		if (!wvrt_pool_grow_queue_locked(pool, needed) ||
			!wvrt_pool_grow_worker_locked(pool, needed)) { return NULL; }
	}
	++pool->reserved;
	++pool->references;
	return pool;
}

// Reserve a waiting slot without taking any job data from the producer.
WvrtWorkerPermit *wvrt_worker_pool_reserve(WvrtWorkerPool *pool) {
	if (pool == NULL) { return NULL; }
	wvrt_pool_check(pthread_mutex_lock(&pool->lock), "could not lock pool admission");
	WvrtWorkerPermit *permit = wvrt_pool_reserve_locked(pool);
	wvrt_pool_check(pthread_mutex_unlock(&pool->lock), "could not unlock pool admission");
	return permit;
}

// Condition waits reacquire the mutex before cancellation runs their cleanup.
static void wvrt_pool_unlock_wait(void *context) {
	WvrtWorkerPool *pool = context;
	wvrt_pool_check(pthread_mutex_unlock(&pool->lock), "could not unlock waiting worker pool");
}

// Wait only while a queued frame can free capacity independently of the producer.
WvrtWorkerPermit *wvrt_worker_pool_reserve_wait(WvrtWorkerPool *pool) {
	if (pool == NULL) { return NULL; }
	wvrt_pool_check(pthread_mutex_lock(&pool->lock), "could not lock waiting pool admission");
	WvrtWorkerPermit *permit;
	pthread_cleanup_push(wvrt_pool_unlock_wait, pool);
	// Full capacity held solely by unused permits requires the producer to act.
	while (pool->accepting && pool->waiting != 0 &&
		pool->references != SIZE_MAX && !wvrt_pool_can_reserve(pool)) {
		wvrt_pool_check(pthread_cond_wait(&pool->admission, &pool->lock), "could not wait for pool capacity");
	}
	permit = wvrt_pool_reserve_locked(pool);
	pthread_cleanup_pop(1);
	return permit;
}

// An explicit close leaves outstanding reservations usable and closes once they have all been resolved.
bool wvrt_worker_pool_close(WvrtWorkerPool *pool) {
	if (pool == NULL) { return false; }
	int previous = wvrt_pool_disable_cancellation();
	wvrt_pool_check(pthread_mutex_lock(&pool->lock), "could not lock worker pool shutdown");
	bool closed = pool->reserved == 0;
	// Wake admission waiters before draining work from a closed queue.
	if (closed) {
		pool->accepting = false;
		wvrt_pool_check(pthread_cond_broadcast(&pool->admission), "could not signal closed admission");
	}
	bool join = wvrt_pool_stop_locked(pool);
	wvrt_pool_check(pthread_mutex_unlock(&pool->lock), "could not unlock worker pool shutdown");
	if (join) { wvrt_pool_join(pool); }
	(void)pthread_setcancelstate(previous, NULL);
	return closed;
}

// Retire the public owner. Unused reservations keep the already admitted capacity live.
void wvrt_worker_pool_drop(WvrtWorkerPool *pool) {
	if (pool == NULL) { return; }
	int previous = wvrt_pool_disable_cancellation();
	wvrt_pool_check(pthread_mutex_lock(&pool->lock), "could not retire worker pool owner");
	pool->accepting = false;
	wvrt_pool_check(pthread_cond_broadcast(&pool->admission), "could not signal retired admission");
	bool join = wvrt_pool_stop_locked(pool);
	wvrt_pool_check(pthread_mutex_unlock(&pool->lock), "could not unlock retired worker pool");
	if (join) { wvrt_pool_join(pool); }
	wvrt_pool_release(pool);
	(void)pthread_setcancelstate(previous, NULL);
}

// Cancel unused admission and finish a deferred shutdown if this was its last reservation.
void wvrt_worker_permit_drop(WvrtWorkerPermit *pool) {
	if (pool == NULL) { return; }
	int previous = wvrt_pool_disable_cancellation();
	wvrt_pool_check(pthread_mutex_lock(&pool->lock), "could not release worker reservation");
	--pool->reserved;
	wvrt_pool_check(pthread_cond_signal(&pool->admission), "could not signal released admission");
	bool join = wvrt_pool_stop_locked(pool);
	wvrt_pool_check(pthread_mutex_unlock(&pool->lock), "could not unlock released worker reservation");
	if (join) { wvrt_pool_join(pool); }
	wvrt_pool_release(pool);
	(void)pthread_setcancelstate(previous, NULL);
}

// Convert one reservation into a queued frame and transfer its reference to the receipt.
static void wvrt_pool_enqueue(WvrtWorkerPermit *pool, wvrt_worker_receipt *frame) {
	wvrt_pool_check(pthread_mutex_lock(&pool->lock), "could not enqueue pooled worker");
	frame->pool = pool;
	--pool->reserved;
	size_t next = (pool->first + pool->waiting) % pool->capacity;
	pool->queue[next] = frame;
	++pool->waiting;
	wvrt_pool_check(pthread_cond_signal(&pool->available), "could not signal pooled job");
	bool join = wvrt_pool_stop_locked(pool);
	wvrt_pool_check(pthread_mutex_unlock(&pool->lock), "could not unlock queued worker");
	if (join) { wvrt_pool_join(pool); }
}

// Retire a pooled receipt without joining its reusable worker thread.
static const char *wvrt_pool_retire(wvrt_worker_receipt *worker, wvrt_array **result) {
	WvrtWorkerPool *pool = worker->pool;
	wvrt_pool_check(pthread_mutex_lock(&pool->lock), "could not lock pooled result");
	// Publication and retirement of the last frame access share the pool mutex.
	while (!atomic_load_explicit(&worker->done, memory_order_acquire)) {
		wvrt_pool_check(pthread_cond_wait(&pool->completed, &pool->lock), "could not wait for pooled result");
	}
	*result = worker->result;
	wvrt_pool_check(pthread_mutex_unlock(&pool->lock), "could not unlock pooled result");
	free(worker);
	wvrt_pool_release(pool);
	return *result == NULL ? "joined worker exited without returning" : NULL;
}

// Initialize the frame before passing it to a thread or scheduler.
static void wvrt_worker_prepare(wvrt_worker_receipt *worker, WvrtWorkerEntry handler,
	wvrt_array *job, WvrtWorkerSite site) {
	worker->handler = handler;
	worker->job = job;
	worker->result = NULL;
	worker->origin = site;
	worker->pool = NULL;
	atomic_init(&worker->done, false);
}

// Only a successfully created thread owns the input in the prepared frame.
static bool wvrt_worker_try_start(wvrt_worker_receipt *worker, WvrtWorkerEntry handler,
	wvrt_array *job, WvrtWorkerSite site) {
	wvrt_worker_prepare(worker, handler, job, site);
	return pthread_create(&worker->thread, NULL, wvrt_worker_run, worker) == 0;
}

// Start a frame with either lexical storage in the joined call or heap storage in a receipt.
static void wvrt_worker_start(wvrt_worker_receipt *worker, WvrtWorkerEntry handler,
	wvrt_array *job, WvrtWorkerSite site, bool submitted) {
	// An unsuccessful launch leaves both the job and the frame with the submitting thread.
	if (!wvrt_worker_try_start(worker, handler, job, site)) {
		if (submitted) { free(worker); }
		wvrt_array_drop(job);
		wvrt_trap_at_span(site.file, site.start, site.end,
			submitted ? "could not start submitted worker" : "could not start joined worker");
	}
}

// Wait for the frame's final access, then let the caller handle its result and any error.
static const char *wvrt_worker_retire(wvrt_worker_receipt *worker, bool submitted, wvrt_array **result) {
	*result = NULL;
	if (worker == NULL) { return "cannot join an empty worker receipt"; }
	if (worker->pool != NULL) { return wvrt_pool_retire(worker, result); }
	const bool joined = pthread_join(worker->thread, NULL) == 0;
	// Wait for publication if a failed join left the child running.
	if (!joined) {
		// The worker owns the frame until its final access has been published.
		while (!atomic_load_explicit(&worker->done, memory_order_acquire)) {
			(void)sched_yield();
		}
	}
	*result = worker->result;
	if (submitted) { free(worker); }
	if (!joined) { return "could not join worker"; }
	if (*result == NULL) { return "joined worker exited without returning"; }
	return NULL;
}

// Transfer the completed owner while releasing it if pending cancellation interrupts delivery.
static wvrt_array *wvrt_worker_deliver(wvrt_array *result, int previous_cancel) {
	pthread_cleanup_push(wvrt_worker_cancel_delivery, result);
	(void)pthread_setcancelstate(previous_cancel, NULL);
	pthread_testcancel();
	pthread_cleanup_pop(0);
	return result;
}

// Retire a single worker, delivering its result or dropping it at scope exit.
static wvrt_array *wvrt_worker_finish(wvrt_worker_receipt *worker, WvrtWorkerSite site,
	int previous_cancel, bool submitted, bool deliver) {
	wvrt_array *result;
	const char *error = wvrt_worker_retire(worker, submitted, &result);
	// A failed join still releases the array the handler produced.
	if (error != NULL) {
		wvrt_array_drop(result);
		wvrt_trap_at_span(site.file, site.start, site.end, error);
	}
	// Scope cleanup takes responsibility for an unclaimed result.
	if (!deliver) {
		wvrt_array_drop(result);
		result = NULL;
	}
	return wvrt_worker_deliver(result, previous_cancel);
}
#else
// Targets without native threads report an unavailable pool through the open result.
WvrtWorkerPool *wvrt_worker_pool_open(int32_t threads, int32_t capacity) {
	(void)threads;
	(void)capacity;
	return NULL;
}

// Unsupported targets cannot service a lazy reservation either.
WvrtWorkerPool *wvrt_worker_pool_open_lazy(uint32_t threads, uint32_t capacity) {
	(void)threads;
	(void)capacity;
	return NULL;
}

// There is no waiting capacity on targets without native threads.
WvrtWorkerPermit *wvrt_worker_pool_reserve(WvrtWorkerPool *pool) {
	(void)pool;
	return NULL;
}

// Waiting cannot make reservation possible without a native thread pool.
WvrtWorkerPermit *wvrt_worker_pool_reserve_wait(WvrtWorkerPool *pool) {
	return wvrt_worker_pool_reserve(pool);
}

// A missing pool cannot be explicitly closed.
bool wvrt_worker_pool_close(WvrtWorkerPool *pool) {
	(void)pool;
	return false;
}

// A lexical owner may contain the null result of open.
void wvrt_worker_pool_drop(WvrtWorkerPool *pool) {
	(void)pool;
}

// Null reservations need no cleanup.
void wvrt_worker_permit_drop(WvrtWorkerPermit *permit) {
	(void)permit;
}
#endif

// Transfer the lexical pool or permit owner out of its original slot.
WvrtWorkerPool *wvrt_worker_pool_take(WvrtWorkerPool **slot) {
	WvrtWorkerPool *pool = *slot;
	*slot = NULL;
	return pool;
}

// Reject failed reservation before the generated submission evaluates its job operand.
WvrtWorkerPermit *wvrt_worker_permit_take_at_span(WvrtWorkerPermit **slot,
	int32_t file, uint32_t start, uint32_t end) {
	if (*slot == NULL) { wvrt_trap_at_span(file, start, end, "cannot submit without a worker permit"); }
	return wvrt_worker_pool_take(slot);
}

#ifdef WVRT_POSIX_WORKERS
// Retire an enqueued receipt if cancellation interrupts its delivery to the producer.
static void wvrt_pool_cancel_receipt(void *receipt) {
	wvrt_worker_receipt_drop(receipt);
}
#endif

// Consume the reservation and the already evaluated job, returning an ordinary worker receipt.
static wvrt_worker_receipt *wvrt_worker_submit_on(WvrtWorkerEntry handler,
	WvrtWorkerPermit *permit, wvrt_array *job, WvrtWorkerSite site) {
	// A native caller can bypass the generated reservation check.
	if (permit == NULL) {
		wvrt_array_drop(job);
		wvrt_trap_at_span(site.file, site.start, site.end, "cannot submit without a worker permit");
	}
#ifdef WVRT_POSIX_WORKERS
	const int previous = wvrt_pool_disable_cancellation();
	wvrt_worker_receipt *worker = malloc(sizeof *worker);
	// The failed submission still owns both operands and must release them.
	if (worker == NULL) {
		wvrt_array_drop(job);
		wvrt_worker_permit_drop(permit);
		wvrt_trap_at_span(site.file, site.start, site.end, "could not allocate pooled worker");
	}
	wvrt_worker_prepare(worker, handler, job, site);
	wvrt_pool_enqueue(permit, worker);
	pthread_cleanup_push(wvrt_pool_cancel_receipt, worker);
	(void)pthread_setcancelstate(previous, NULL);
	pthread_testcancel();
	pthread_cleanup_pop(0);
	return worker;
#else
	(void)handler;
	wvrt_array_drop(job);
	wvrt_trap_at_span(site.file, site.start, site.end, "could not start pooled worker");
#endif
}

// Submit the original array-to-array handler and its existing descriptor.
wvrt_worker_receipt *wvrt_worker_spawn_on_at_span(wvrt_array *(*handler)(wvrt_array *),
	WvrtWorkerPermit *permit, wvrt_array *job, int32_t file, uint32_t start, uint32_t end) {
	return wvrt_worker_submit_on((WvrtWorkerEntry){.array = handler}, permit, job, (WvrtWorkerSite){file, start, end});
}

// Box an inline job before admission. A zero size passes an existing array descriptor.
wvrt_worker_receipt *wvrt_worker_spawn_on_record_at_span(wvrt_record_worker handler, WvrtWorkerPermit *permit,
	void *job, size_t size, size_t alignment, void (*drop)(void *), int32_t file, uint32_t start, uint32_t end) {
	// A native caller can bypass permit validation before evaluating the job.
	if (size != 0 && permit == NULL) {
		if (drop != NULL) { drop(job); }
		wvrt_trap_at_span(file, start, end, "cannot submit without a worker permit");
	}
	// Pack only inline values. An array job can pass through its existing descriptor.
	if (size != 0) {
		wvrt_array *box = wvrt_worker_try_pack(job, size, alignment);
		// Until the box exists, this submission still owns the original inline value.
		if (box == NULL) {
			if (drop != NULL) { drop(job); }
			wvrt_worker_permit_drop(permit);
			wvrt_trap_at_span(file, start, end, "could not allocate worker record");
		}
		box->wvrt_drop_element = drop;
		job = box;
	}
	return wvrt_worker_submit_on((WvrtWorkerEntry){.record = handler}, permit, job, (WvrtWorkerSite){file, start, end});
}

// Keep the joined call's frame on the stack until the thread has stopped using it.
static wvrt_array *wvrt_worker_run_joined(WvrtWorkerEntry handler, wvrt_array *job, WvrtWorkerSite site) {
#ifdef WVRT_POSIX_WORKERS
	const int previous = wvrt_worker_protect(site, job);
	wvrt_worker_receipt worker;
	wvrt_worker_start(&worker, handler, job, site, false);
	return wvrt_worker_finish(&worker, site, previous, false, true);
#else
	(void)handler;
	wvrt_array_drop(job);
	wvrt_trap_at_span(site.file, site.start, site.end, "could not start joined worker");
#endif
}

// Transfer a job to a heap-backed frame whose lifetime extends beyond submission.
static wvrt_worker_receipt *wvrt_worker_submit(WvrtWorkerEntry handler, wvrt_array *job, WvrtWorkerSite site) {
#ifdef WVRT_POSIX_WORKERS
	wvrt_worker_receipt *worker = malloc(sizeof *worker);
	// Allocation failure leaves the evaluated input with the submitting scope.
	if (worker == NULL) {
		wvrt_array_drop(job);
		wvrt_trap_at_span(site.file, site.start, site.end, "could not allocate submitted worker");
	}
	wvrt_worker_start(worker, handler, job, site, true);
	return worker;
#else
	(void)handler;
	wvrt_array_drop(job);
	wvrt_trap_at_span(site.file, site.start, site.end, "could not start submitted worker");
#endif
}

// Launch and collect the original array-to-array handler without boxing.
wvrt_array *wvrt_worker_spawn_join_at_span(wvrt_array *(*handler)(wvrt_array *), wvrt_array *job,
	int32_t file, uint32_t start, uint32_t end) {
	return wvrt_worker_run_joined((WvrtWorkerEntry){.array = handler}, job, (WvrtWorkerSite){file, start, end});
}

// Submit the original array-to-array handler without boxing.
wvrt_worker_receipt *wvrt_worker_spawn_at_span(wvrt_array *(*handler)(wvrt_array *), wvrt_array *job,
	int32_t file, uint32_t start, uint32_t end) {
	return wvrt_worker_submit((WvrtWorkerEntry){.array = handler}, job, (WvrtWorkerSite){file, start, end});
}

// Launch and collect an ordinary Wove handler with a record at either endpoint.
wvrt_array *wvrt_worker_spawn_join_record_at_span(wvrt_record_worker handler, wvrt_array *job,
	int32_t file, uint32_t start, uint32_t end) {
	return wvrt_worker_run_joined((WvrtWorkerEntry){.record = handler}, job, (WvrtWorkerSite){file, start, end});
}

// Submit the adapted handler to a fresh thread and keep the standard lexical receipt.
wvrt_worker_receipt *wvrt_worker_spawn_record_at_span(wvrt_record_worker handler, wvrt_array *job,
	int32_t file, uint32_t start, uint32_t end) {
	return wvrt_worker_submit((WvrtWorkerEntry){.record = handler}, job, (WvrtWorkerSite){file, start, end});
}

// Clear the original lexical slot before handing its frame to a new owner.
wvrt_worker_receipt *wvrt_worker_receipt_take(wvrt_worker_receipt **slot) {
	wvrt_worker_receipt *worker = *slot;
	*slot = NULL;
	return worker;
}

// Consume the receipt and deliver its result at the explicit join site.
wvrt_array *wvrt_worker_join_at_span(wvrt_worker_receipt **slot, int32_t file, uint32_t start, uint32_t end) {
#ifdef WVRT_POSIX_WORKERS
	const WvrtWorkerSite site = {file, start, end};
	// A receipt with an empty slot has already transferred its frame.
	if (*slot != NULL) {
		const int previous = wvrt_worker_protect(site, NULL);
		return wvrt_worker_finish(wvrt_worker_receipt_take(slot), site, previous, true, true);
	}
#else
	(void)slot;
#endif
	wvrt_trap_at_span(file, start, end, "cannot join an empty worker receipt");
}

// An untouched lexical receipt waits and drops its result at the original submission site.
void wvrt_worker_receipt_drop(wvrt_worker_receipt *worker) {
#ifdef WVRT_POSIX_WORKERS
	if (worker == NULL) { return; }
	const WvrtWorkerSite site = worker->origin;
	const int previous = wvrt_worker_protect(site, NULL);
	(void)wvrt_worker_finish(worker, site, previous, true, false);
#else
	(void)worker;
#endif
}

// Publish new capacity only after aligned allocation and copying the live prefix succeed.
bool wvrt_array_try_reserve(wvrt_array *wvrtbuffer, uint32_t wvrtcapacity) {
	if (wvrtcapacity <= wvrtbuffer->wvrt_capacity) { return true; }
	size_t wvrt_size = wvrtbuffer->wvrt_element_size;
	void *wvrt_storage = wvrt_calloc((size_t)wvrtcapacity, wvrt_size,
		wvrtbuffer->wvrt_element_alignment);
	if (wvrt_storage == NULL) { return false; }
	memcpy(wvrt_storage, wvrtbuffer->wvrt_items, (size_t)wvrtbuffer->wvrt_length * wvrt_size);
	free(wvrtbuffer->wvrt_items);
	wvrtbuffer->wvrt_items = wvrt_storage;
	wvrtbuffer->wvrt_capacity = wvrtcapacity;
	wvrtbuffer->wvrt_spare = 0;
	return true;
}

// Trap at the written reserve operation if its requested capacity cannot be provided.
void wvrt_array_reserve_at_span(wvrt_array *wvrtbuffer, uint32_t wvrtcapacity,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// The checked reserve leaves the original descriptor intact on failure.
	if (!wvrt_array_try_reserve(wvrtbuffer, wvrtcapacity)) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "could not grow array");
	}
}

// Preserve the current allocation if it already covers the requested live extent.
static bool wvrt_array_try_grow_to(wvrt_array *buffer, uint32_t length) {
	if (length <= buffer->wvrt_capacity) { return true; }
	uint32_t capacity = buffer->wvrt_capacity;
	uint32_t next = capacity > UINT32_MAX / 2 ? UINT32_MAX : capacity * 2;
	if (next < length) { next = length; }
	return wvrt_array_try_reserve(buffer, next);
}

// Copy the complete checked view only when there is room for all of it.
bool wvrt_array_try_extend(wvrt_array *buffer, wvrt_slice source) {
	if (source.wvrt_length == 0) { return true; }
	uint32_t length = buffer->wvrt_length;
	size_t size = buffer->wvrt_element_size;
	// Reject an unrepresentable length or a descriptor with a different element stride.
	if (source.wvrt_length > UINT32_MAX - length ||
		source.wvrt_element_size != size) {
		return false;
	}
	uint32_t next = length + source.wvrt_length;
	if (!wvrt_array_try_grow_to(buffer, next)) { return false; }
	memcpy((unsigned char *)buffer->wvrt_items + (size_t)length * size,
		source.wvrt_items, (size_t)source.wvrt_length * size);
	buffer->wvrt_length = next;
	buffer->wvrt_spare = 0;
	return true;
}

// Check half-open byte ranges without adding potentially overflowing pointer values.
static bool wvrt_byte_ranges_overlap(const void *left, size_t left_bytes, const void *right, size_t right_bytes) {
	if (left_bytes == 0 || right_bytes == 0) { return false; }
	uintptr_t a = (uintptr_t)left;
	uintptr_t b = (uintptr_t)right;
	return a <= b ? b - a < left_bytes : a - b < right_bytes;
}

// Check the count before multiplying and make sure every nonempty range has a representable end.
static bool wvrt_c_export_extent(const void *items, size_t count, size_t width, size_t alignment, size_t *bytes) {
	if (count > UINT32_MAX || width == 0 || alignment == 0 || count > SIZE_MAX / width) { return false; }
	size_t extent = count * width;
	uintptr_t address = (uintptr_t)items;
	// A wrapper supplies aligned local storage for empty views.
	if (extent != 0 && (items == NULL || address % alignment != 0 || extent > UINTPTR_MAX - address)) {
		return false;
	}
	*bytes = extent;
	return true;
}

// Validate every view before calling Wove. The result is used only after the loans end.
int32_t wvrt_c_export_validate(wvrt_c_export_view *views, size_t length,
	const void *result, size_t result_width, size_t result_alignment) {
	enum { success = 0, invalid_argument = 1, overlap = 2 };
	size_t result_bytes;
	// A void wrapper supplies no result destination.
	if (result_width != 0 && !wvrt_c_export_extent(result, 1, result_width, result_alignment, &result_bytes)) {
		return invalid_argument;
	}
	// Match source order. Each prior view has already passed extent and alignment checks.
	for (size_t i = 0; i < length; ++i) {
		wvrt_c_export_view *view = &views[i];
		// The exact extent is an element count, independent of the native byte stride.
		if ((view->wvrt_has_exact_count && view->wvrt_count != (size_t)view->wvrt_exact_count) ||
			!wvrt_c_export_extent(view->wvrt_items, view->wvrt_count, view->wvrt_width, view->wvrt_alignment, &view->wvrt_bytes)) {
			return invalid_argument;
		}
		// Shared ranges can alias. Exclusive loans exclude every intersecting view.
		for (size_t j = 0; j < i; ++j) {
			const wvrt_c_export_view *other = &views[j];
			// Empty and adjacent ranges do not overlap.
			if ((view->wvrt_writable || other->wvrt_writable) &&
				wvrt_byte_ranges_overlap(view->wvrt_items, view->wvrt_bytes, other->wvrt_items, other->wvrt_bytes)) {
				return overlap;
			}
		}
	}
	return success;
}

// Copy the entire source prefix after validating both descriptors and their separation.
bool wvrt_slice_try_copy(wvrt_mut_slice destination, wvrt_slice source) {
	size_t size = destination.wvrt_element_size;
	// A failed shape or element-stride check leaves both views untouched.
	if (source.wvrt_length > destination.wvrt_length ||
		size == 0 || source.wvrt_element_size != size ||
		(size_t)destination.wvrt_length > SIZE_MAX / size) {
		return false;
	}
	if (source.wvrt_length == 0) { return true; }
	if (destination.wvrt_items == NULL || source.wvrt_items == NULL) { return false; }
	size_t source_bytes = (size_t)source.wvrt_length * size;
	size_t destination_bytes = (size_t)destination.wvrt_length * size;
	// Checked Wove loans are disjoint. Refuse overlapping descriptors at the C boundary as well.
	if (wvrt_byte_ranges_overlap(destination.wvrt_items, destination_bytes, source.wvrt_items, source_bytes)) {
		return false;
	}
	memcpy(destination.wvrt_items, source.wvrt_items, source_bytes);
	return true;
}

// Append a captured value, leaving the live prefix intact if storage cannot grow.
static const char *wvrt_array_try_append(wvrt_array *buffer, const void *value) {
	uint32_t length = buffer->wvrt_length;
	if (length == UINT32_MAX) { return "array length overflow"; }
	if (!wvrt_array_try_grow_to(buffer, length + 1)) { return "could not grow array"; }
	size_t size = buffer->wvrt_element_size;
	memcpy((unsigned char *)buffer->wvrt_items + (size_t)length * size, value, size);
	buffer->wvrt_length = length + 1;
	buffer->wvrt_spare = 0;
	return NULL;
}

// The caller keeps its captured value alive until a successful append.
bool wvrt_array_try_push(wvrt_array *buffer, const void *value) {
	return wvrt_array_try_append(buffer, value) == NULL;
}

// Append a value captured outside the array, growing geometrically when needed.
void wvrt_array_push_at_span(wvrt_array *wvrtbuffer, const void *wvrtvalue,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	const char *error = wvrt_array_try_append(wvrtbuffer, wvrtvalue);
	if (error != NULL) { wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, error); }
}

// Reserve receipt space before making any transfer visible to a new thread.
// A nonzero size requests a record box; size zero passes the original array descriptor.
bool wvrt_worker_try_spawn_at_span(wvrt_array *queue, wvrt_array *(*array)(wvrt_array *),
	wvrt_record_worker record, void *job, size_t size, size_t alignment, int32_t file, uint32_t start, uint32_t end) {
#ifdef WVRT_POSIX_WORKERS
	if (queue == NULL || job == NULL) { return false; }
	uint32_t length = queue->wvrt_length;
	if (length == UINT32_MAX || !wvrt_array_try_grow_to(queue, length + 1)) { return false; }
	wvrt_array *payload = size == 0 ? job : wvrt_worker_try_pack(job, size, alignment);
	if (payload == NULL) { return false; }
	wvrt_worker_receipt *worker = malloc(sizeof *worker);
	WvrtWorkerEntry handler = {.array = array, .record = record};
	WvrtWorkerSite site = {file, start, end};
	// Until launch succeeds the caller still owns the job. Discard only the transport.
	if (worker == NULL || !wvrt_worker_try_start(worker, handler, payload, site)) {
		free(worker);
		if (size != 0) { wvrt_array_drop(payload); }
		return false;
	}
	// The exclusive queue already has room. Publication cannot allocate or fail.
	((wvrt_worker_receipt **)queue->wvrt_items)[length] = worker;
	queue->wvrt_length = length + 1;
	queue->wvrt_spare = 0;
	return true;
#else
	(void)queue;
	(void)array;
	(void)record;
	(void)job;
	(void)size;
	(void)alignment;
	(void)file;
	(void)start;
	(void)end;
	return false;
#endif
}

// Consume one reservation on either outcome; failure leaves the evaluated job and queue membership untouched.
bool wvrt_worker_try_spawn_on_at_span(wvrt_array *queue, WvrtWorkerPermit *permit,
	wvrt_array *(*array)(wvrt_array *), wvrt_record_worker record, void *job, size_t size, size_t alignment,
	int32_t file, uint32_t start, uint32_t end) {
#ifdef WVRT_POSIX_WORKERS
	if (permit == NULL) { return false; }
	const int previous = wvrt_pool_disable_cancellation();
	wvrt_worker_receipt *worker = NULL;
	wvrt_array *payload = NULL;
	bool submitted = false;
	// Capacity is reserved before frame or record allocation; failure never transfers a receipt into the queue.
	if (queue != NULL && job != NULL && queue->wvrt_length != UINT32_MAX &&
		wvrt_array_try_grow_to(queue, queue->wvrt_length + 1)) {
		worker = malloc(sizeof *worker);
		// A failed frame allocation leaves the evaluated job wholly with the caller.
		if (worker != NULL) {
			payload = size == 0 ? job : wvrt_worker_try_pack(job, size, alignment);
			// Input remains with the caller until both the receipt and its transport exist.
			if (payload != NULL) {
				WvrtWorkerEntry handler = {.array = array, .record = record};
				wvrt_worker_prepare(worker, handler, payload, (WvrtWorkerSite){file, start, end});
				wvrt_pool_enqueue(permit, worker);
				((wvrt_worker_receipt **)queue->wvrt_items)[queue->wvrt_length++] = worker;
				queue->wvrt_spare = 0;
				submitted = true;
			}
		}
	}
	// Failed packing has not moved any owned record fields out of the original job.
	if (!submitted) {
		free(worker);
		wvrt_worker_permit_drop(permit);
	}
	(void)pthread_setcancelstate(previous, NULL);
	return submitted;
#else
	(void)queue; (void)permit; (void)array; (void)record; (void)job;
	(void)size; (void)alignment; (void)file; (void)start; (void)end;
	return false;
#endif
}

// Create the empty owner of a FIFO sequence of joinable worker frames.
wvrt_array *wvrt_worker_queue_at_span(int32_t file, uint32_t start, uint32_t end) {
	wvrt_array *queue = wvrt_array_try_new(0, sizeof(wvrt_worker_receipt *), _Alignof(wvrt_worker_receipt *));
	if (queue == NULL) { wvrt_trap_at_span(file, start, end, "could not allocate worker receipt queue"); }
	return queue;
}

#ifdef WVRT_POSIX_WORKERS
// Retire every remaining receipt, remembering the first failed worker's submission span.
static const char *wvrt_worker_queue_drain(wvrt_array *queue, WvrtWorkerSite *site) {
	const char *first_error = NULL;
	if (queue == NULL) { return NULL; }
	wvrt_worker_receipt **items = queue->wvrt_items;
	// Collection clears a slot before retiring it, so a partial drain skips completed frames.
	for (uint32_t index = 0; index < queue->wvrt_length; ++index) {
		wvrt_worker_receipt *worker = items[index];
		if (worker == NULL) { continue; }
		WvrtWorkerSite origin = worker->origin;
		wvrt_array *result;
		const char *error = wvrt_worker_retire(worker, true, &result);
		wvrt_array_drop(result);
		// A later join error cannot prevent other frames from being retired.
		if (error != NULL && first_error == NULL) {
			first_error = error;
			*site = origin;
		}
	}
	wvrt_array_drop(queue);
	return first_error;
}
#endif

// Release a lexical queue and discard every result that was never claimed.
void wvrt_worker_queue_drop(wvrt_array *queue) {
	if (queue == NULL) { return; }
#ifdef WVRT_POSIX_WORKERS
	wvrt_worker_receipt **items = queue->wvrt_items;
	WvrtWorkerSite site = queue->wvrt_length == 0 ? (WvrtWorkerSite){0, 0, 0} : items[0]->origin;
	const int previous = wvrt_worker_protect(site, NULL);
	const char *error = wvrt_worker_queue_drain(queue, &site);
	if (error != NULL) { wvrt_trap_at_span(site.file, site.start, site.end, error); }
	(void)wvrt_worker_deliver(NULL, previous);
#else
	wvrt_array_drop(queue);
#endif
}

// Append an evaluated receipt and preserve queue ownership until storage growth succeeds.
void wvrt_worker_queue_push_at_span(wvrt_array **slot, wvrt_worker_receipt *receipt,
	int32_t file, uint32_t start, uint32_t end) {
	if (*slot != NULL && receipt != NULL && wvrt_array_try_append(*slot, &receipt) == NULL) { return; }
#ifdef WVRT_POSIX_WORKERS
	WvrtWorkerSite site = {file, start, end};
	(void)wvrt_worker_protect(site, NULL);
	(void)wvrt_worker_queue_drain(wvrt_array_take(slot), &site);
	// The incoming receipt was transferred out of its lexical slot before the append.
	if (receipt != NULL) {
		wvrt_array *result;
		(void)wvrt_worker_retire(receipt, true, &result);
		wvrt_array_drop(result);
	}
#else
	wvrt_array_drop(wvrt_array_take(slot));
#endif
	wvrt_trap_at_span(file, start, end, "could not append worker receipt");
}

// Transfer the oldest receipt and retain the remaining receipts in enqueue order.
wvrt_worker_receipt *wvrt_worker_queue_pop_front_at_span(wvrt_array *queue,
	int32_t file, uint32_t start, uint32_t end) {
	wvrt_worker_receipt *receipt;
	wvrt_array_remove_at_span(queue, 0, &receipt, file, start, end);
	return receipt;
}

#ifdef WVRT_POSIX_WORKERS
// Observe only this caller's same-pool predicate; publication and sleep share the publisher mutex.
static int32_t wvrt_worker_queue_ready_index(WvrtWorkerPool *pool, wvrt_array *queue,
	bool wait, WvrtWorkerSite site) {
	if (queue == NULL) { wvrt_trap_at_span(site.file, site.start, site.end, "cannot inspect an empty worker queue slot"); }
	if (queue->wvrt_length == 0) { return -1; }
	// Nonempty observations need one live publisher and a representable borrowed index.
	if (pool == NULL || queue->wvrt_length > INT32_MAX) {
		wvrt_trap_at_span(site.file, site.start, site.end, "invalid pool for ready worker queue");
	}
	wvrt_worker_receipt **items = queue->wvrt_items;
	int32_t ready = -1;
	bool valid = true;
	wvrt_pool_check(pthread_mutex_lock(&pool->lock), "could not lock ready worker queue");
	pthread_cleanup_push(wvrt_pool_unlock_wait, pool);
	// Existing joins still accept mixed queues; this wait must use the CV that publishes every eligible frame.
	for (uint32_t index = 0; index < queue->wvrt_length; ++index) {
		if (items[index] == NULL || items[index]->pool != pool) { valid = false; break; }
	}
	// Spurious and unrelated completions cannot satisfy another caller's owned predicate.
	while (valid) {
		// A completed frame remains owned and done until the caller explicitly takes and joins it.
		for (uint32_t index = 0; index < queue->wvrt_length; ++index) {
			if (atomic_load_explicit(&items[index]->done, memory_order_acquire)) { ready = (int32_t)index; break; }
		}
		if (ready >= 0 || !wait) { break; }
		wvrt_pool_check(pthread_cond_wait(&pool->completed, &pool->lock), "could not wait for ready worker queue");
	}
	pthread_cleanup_pop(1);
	if (!valid) { wvrt_trap_at_span(site.file, site.start, site.end, "ready worker queue contains receipts from another pool"); }
	return ready;
}
#endif

// An empty queue needs no pool; nonempty queries borrow every receipt without collecting one.
bool wvrt_worker_queue_has_ready_at_span(WvrtWorkerPool *pool, wvrt_array *queue,
	int32_t file, uint32_t start, uint32_t end) {
#ifdef WVRT_POSIX_WORKERS
	return wvrt_worker_queue_ready_index(pool, queue, false, (WvrtWorkerSite){file, start, end}) >= 0;
#else
	(void)pool; (void)queue; (void)file; (void)start; (void)end;
	return false;
#endif
}

// Return a nonconsuming notification; the caller retains every receipt and freezes its queue until use.
int32_t wvrt_worker_queue_wait_ready_index_at_span(WvrtWorkerPool *pool, wvrt_array *queue,
	int32_t file, uint32_t start, uint32_t end) {
#ifdef WVRT_POSIX_WORKERS
	return wvrt_worker_queue_ready_index(pool, queue, true, (WvrtWorkerSite){file, start, end});
#else
	(void)pool; (void)queue; (void)file; (void)start; (void)end;
	return -1;
#endif
}

// Wait under a borrowed predicate, then move exactly the selected owner into the normal lexical receipt path.
wvrt_worker_receipt *wvrt_worker_queue_pop_ready_at_span(WvrtWorkerPool *pool, wvrt_array *queue,
	int32_t file, uint32_t start, uint32_t end) {
#ifdef WVRT_POSIX_WORKERS
	const int previous = wvrt_worker_protect((WvrtWorkerSite){file, start, end}, NULL);
	int32_t index = wvrt_worker_queue_wait_ready_index_at_span(pool, queue, file, start, end);
	if (index < 0) { wvrt_trap_at_span(file, start, end, "cannot take a ready receipt from an empty worker queue"); }
	wvrt_worker_receipt *receipt;
	wvrt_array_remove_at_span(queue, (uint32_t)index, &receipt, file, start, end);
	pthread_cleanup_push(wvrt_pool_cancel_receipt, receipt);
	(void)pthread_setcancelstate(previous, NULL);
	pthread_testcancel();
	pthread_cleanup_pop(0);
	return receipt;
#else
	(void)pool; (void)queue;
	wvrt_trap_at_span(file, start, end, "could not wait for ready worker queue");
#endif
}

typedef struct {
	size_t stride;
	size_t alignment;
	size_t value_offset;
	void (*drop)(void *);
	bool boxed;
} WvrtWorkerResultLayout;

// Retire each receipt into the exact output array representation in enqueue order.
static wvrt_array *wvrt_worker_collect(wvrt_array **slot, WvrtWorkerResultLayout layout, WvrtWorkerSite site) {
	if (*slot == NULL) { wvrt_trap_at_span(site.file, site.start, site.end, "cannot join an empty worker queue slot"); }
#ifdef WVRT_POSIX_WORKERS
	const int previous = wvrt_worker_protect(site, NULL);
	wvrt_array *queue = wvrt_array_take(slot);
	wvrt_array *results = wvrt_array_try_new(queue->wvrt_length, layout.stride, layout.alignment);
	// Output allocation failure still retires all the consumed receipts.
	if (results == NULL) {
		(void)wvrt_worker_queue_drain(queue, &site);
		wvrt_trap_at_span(site.file, site.start, site.end, "could not allocate worker results");
	}
	results->wvrt_length = 0;
	results->wvrt_drop_element = layout.drop;
	wvrt_worker_receipt **pending = queue->wvrt_items;
	// Only the initialized prefix belongs to the output while collection is in flight.
	for (uint32_t index = 0; index < queue->wvrt_length; ++index) {
		wvrt_worker_receipt *worker = pending[index];
		pending[index] = NULL;
		wvrt_array *result;
		const char *error = wvrt_worker_retire(worker, true, &result);
		// Release the collected prefix, a failed join's result, and all remaining receipts.
		if (error != NULL) {
			wvrt_array_drop(results);
			wvrt_array_drop(result);
			(void)wvrt_worker_queue_drain(queue, &site);
			wvrt_trap_at_span(site.file, site.start, site.end, error);
		}
		unsigned char *item = (unsigned char *)results->wvrt_items + (size_t)index * layout.stride;
		// Unpack a record into its inline value. A wrapped slot starts with its live flag.
		if (layout.boxed) {
			wvrt_worker_unpack(result, item + layout.value_offset);
			if (layout.drop != NULL) { *(bool *)item = true; }
		} else {
			*(wvrt_array **)item = result;
		}
		++results->wvrt_length;
	}
	wvrt_array_drop(queue);
	return wvrt_worker_deliver(results, previous);
#else
	wvrt_array_drop(wvrt_array_take(slot));
	wvrt_array *results = wvrt_array_new_at_span(0, layout.stride, layout.alignment, site.file, site.start, site.end);
	results->wvrt_drop_element = layout.drop;
	return results;
#endif
}

#ifdef WVRT_POSIX_WORKERS
// Leave each original job live until both its frame and any record transport exist.
static wvrt_array *wvrt_worker_map_take(wvrt_array *jobs, uint32_t index,
	wvrt_worker_map_layout layout, const char **error) {
	unsigned char *slot = (unsigned char *)jobs->wvrt_items + (size_t)index * jobs->wvrt_element_size;
	// An owning record's existing array representation carries its live flag before the value.
	if (layout.boxed && layout.slot_drop != NULL && !*(const bool *)slot) {
		*error = "uninitialized array element";
		return NULL;
	}
	// An array job already has its original descriptor and needs no boxing allocation.
	if (!layout.boxed) {
		wvrt_array **row = (wvrt_array **)slot;
		if (*row == NULL) { *error = "uninitialized byte row"; return NULL; }
		wvrt_array *job = *row;
		*row = NULL;
		return job;
	}
	wvrt_array *job = wvrt_worker_try_pack(slot + layout.value_offset, layout.value_size, layout.alignment);
	if (job == NULL) { *error = "could not allocate batch job"; return NULL; }
	job->wvrt_drop_element = layout.value_drop;
	if (layout.slot_drop != NULL) { *(bool *)slot = false; }
	return job;
}
#endif

// Borrow context only inside this blocking call; private frames are drained before any return or trap.
wvrt_array *wvrt_worker_map_on_at_span(WvrtWorkerPool *pool, const void *context,
	wvrt_context_worker handler, wvrt_array *jobs, wvrt_worker_map_layout job_layout,
	wvrt_worker_map_layout result_layout, int32_t file, uint32_t start, uint32_t end) {
	if (jobs == NULL) { wvrt_trap_at_span(file, start, end, "missing batch jobs"); }
#ifdef WVRT_POSIX_WORKERS
	WvrtWorkerSite site = {file, start, end};
	const int previous = wvrt_worker_protect(site, jobs);
#else
	(void)pool;
	(void)context;
	(void)handler;
	(void)job_layout;
#endif
	uint32_t count = jobs->wvrt_length;
	wvrt_array *results = wvrt_array_try_new(count, result_layout.stride, result_layout.alignment);
	// No worker has been admitted while initial output storage is prepared.
	if (results == NULL) {
		wvrt_array_drop(jobs);
		wvrt_trap_at_span(file, start, end, "could not allocate batch results");
	}
	results->wvrt_length = 0;
	results->wvrt_drop_element = result_layout.boxed ? result_layout.slot_drop : wvrt_drop_row;
	// Empty work never asks the pool to start or reserve a worker.
	if (count == 0) {
		wvrt_array_drop(jobs);
#ifdef WVRT_POSIX_WORKERS
		return wvrt_worker_deliver(results, previous);
#else
		return results;
#endif
	}
#ifdef WVRT_POSIX_WORKERS
	wvrt_array *pending = wvrt_array_try_new(count, sizeof(wvrt_worker_receipt *), _Alignof(wvrt_worker_receipt *));
	const char *error = NULL;
	if (pending == NULL) { error = "could not allocate batch receipts"; }
	if (pending != NULL) { pending->wvrt_length = 0; }
	// Receipt storage is bounded by the actual input, independently of the pool's configured limits.
	for (uint32_t index = 0; error == NULL && index < count; ++index) {
		WvrtWorkerPermit *permit = wvrt_worker_pool_reserve_wait(pool);
		if (permit == NULL) { error = "could not reserve batch worker"; break; }
		wvrt_worker_receipt *frame = malloc(sizeof *frame);
		// A failed allocation leaves this job untouched and resolves its unused reservation.
		if (frame == NULL) {
			wvrt_worker_permit_drop(permit);
			error = "could not allocate batch worker";
			break;
		}
		wvrt_array *job = wvrt_worker_map_take(jobs, index, job_layout, &error);
		// Failed packing has not transferred the source slot's owner.
		if (job == NULL) {
			free(frame);
			wvrt_worker_permit_drop(permit);
			break;
		}
		WvrtWorkerEntry entry = {.context_handler = handler, .context = context};
		wvrt_worker_prepare(frame, entry, job, site);
		wvrt_pool_enqueue(permit, frame);
		((wvrt_worker_receipt **)pending->wvrt_items)[pending->wvrt_length++] = frame;
	}
	// Every admitted frame is joined in input order even after admission or result boxing fails.
	for (uint32_t index = 0; pending != NULL && index < pending->wvrt_length; ++index) {
		wvrt_array *result;
		const char *joined = wvrt_worker_retire(((wvrt_worker_receipt **)pending->wvrt_items)[index], true, &result);
		// A failed adapter reports no result; later frames still retain their context until retired.
		if (joined != NULL || error != NULL) {
			if (error == NULL) { error = result == NULL ? "could not produce batch result" : joined; }
			wvrt_array_drop(result);
			continue;
		}
		unsigned char *item = (unsigned char *)results->wvrt_items + (size_t)index * result_layout.stride;
		// Restore each result through its already admitted inline or array-owner layout.
		if (result_layout.boxed) {
			wvrt_worker_unpack(result, item + result_layout.value_offset);
			if (result_layout.slot_drop != NULL) { *(bool *)item = true; }
		} else {
			*(wvrt_array **)item = result;
		}
		++results->wvrt_length;
	}
	wvrt_array_drop(pending);
	wvrt_array_drop(jobs);
	// Context is no longer reachable by a worker before either cleanup or the error is published.
	if (error != NULL) {
		wvrt_array_drop(results);
		wvrt_trap_at_span(file, start, end, error);
	}
	return wvrt_worker_deliver(results, previous);
#else
	wvrt_array_drop(jobs);
	wvrt_array_drop(results);
	wvrt_trap_at_span(file, start, end, "could not start batch workers");
#endif
}

// Preserve the original nested-array ABI and transfer each result descriptor directly.
wvrt_array *wvrt_worker_join_all_at_span(wvrt_array **slot, int32_t file, uint32_t start, uint32_t end) {
	WvrtWorkerResultLayout layout = {sizeof(wvrt_array *), _Alignof(wvrt_array *), 0, wvrt_drop_row, false};
	return wvrt_worker_collect(slot, layout, (WvrtWorkerSite){file, start, end});
}

// Collect uniform record results into the exact generated value or owning-slot layout.
wvrt_array *wvrt_worker_join_all_records_at_span(wvrt_array **slot, size_t stride, size_t alignment,
	size_t value_offset, void (*drop)(void *), int32_t file, uint32_t start, uint32_t end) {
	WvrtWorkerResultLayout layout = {stride, alignment, value_offset, drop, true};
	return wvrt_worker_collect(slot, layout, (WvrtWorkerSite){file, start, end});
}

// Retire the incoming record if its slot could not be appended to the array.
void wvrt_array_push_owned_at_span(wvrt_array *owner, void *slot, int32_t file, uint32_t start, uint32_t end) {
	const char *error = wvrt_array_try_append(owner, slot);
	// Failure leaves the source slot as the only owner of the detached value.
	if (error != NULL) {
		owner->wvrt_drop_element(slot);
		wvrt_trap_at_span(file, start, end, error);
	}
}

// Close an occupied slot without dropping owners moved into the surviving prefix.
static void wvrt_array_erase(wvrt_array *wvrtbuffer, size_t wvrtindex) {
	size_t wvrt_size = wvrtbuffer->wvrt_element_size;
	size_t wvrt_tail = (size_t)wvrtbuffer->wvrt_length - wvrtindex - 1;
	// The final slot falls outside the live prefix and is no longer owned by the array.
	if (wvrt_tail != 0) {
		unsigned char *wvrt_item = (unsigned char *)wvrtbuffer->wvrt_items + wvrtindex * wvrt_size;
		memmove(wvrt_item, wvrt_item + wvrt_size, wvrt_tail * wvrt_size);
	}
	--wvrtbuffer->wvrt_length;
	wvrtbuffer->wvrt_spare = 0;
}

// Copy the removed element into its result before shifting the tail.
void wvrt_array_remove_at_span(wvrt_array *wvrtbuffer, uint32_t wvrtindex, void *wvrtresult,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	size_t wvrt_index = wvrt_array_index_at_span(wvrtbuffer->wvrt_length, wvrtindex,
		wvrtfile, wvrtstart, wvrtend);
	size_t wvrt_size = wvrtbuffer->wvrt_element_size;
	const unsigned char *wvrt_item = (const unsigned char *)wvrtbuffer->wvrt_items + wvrt_index * wvrt_size;
	memcpy(wvrtresult, wvrt_item, wvrt_size);
	wvrt_array_erase(wvrtbuffer, wvrt_index);
}

// Transfer an initialized record and shift the remaining slot ownership with the tail.
void wvrt_array_remove_owned_at_span(wvrt_array *owner, uint32_t index, void *slot,
	int32_t file, uint32_t start, uint32_t end) {
	size_t offset = wvrt_array_index_at_span(owner->wvrt_length, index, file, start, end);
	const void *source = wvrt_array_live_slot(owner->wvrt_items, offset, owner->wvrt_element_size, file, start, end);
	memcpy(slot, source, owner->wvrt_element_size);
	wvrt_array_erase(owner, offset);
}

// Transfer a populated row to its new owner. An unfilled slot has no owner to return.
wvrt_array *wvrt_array_remove_row_at_span(wvrt_array *wvrtbuffer, uint32_t wvrtindex,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	size_t wvrt_index = wvrt_array_index_at_span(wvrtbuffer->wvrt_length, wvrtindex,
		wvrtfile, wvrtstart, wvrtend);
	wvrt_array *wvrt_row = wvrt_array_live_row(wvrtbuffer->wvrt_items, wvrt_index, wvrtfile, wvrtstart, wvrtend);
	wvrt_array_erase(wvrtbuffer, wvrt_index);
	return wvrt_row;
}

// Transfer a visited row without shifting later positions or changing the iteration bound.
wvrt_array *wvrt_array_take_row_at_span(wvrt_array *wvrtbuffer, uint32_t wvrtindex,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	size_t wvrt_index = wvrt_array_index_at_span(wvrtbuffer->wvrt_length, wvrtindex,
		wvrtfile, wvrtstart, wvrtend);
	wvrt_array **wvrt_items = wvrtbuffer->wvrt_items;
	wvrt_array *wvrt_row = wvrt_array_live_row(wvrt_items, wvrt_index, wvrtfile, wvrtstart, wvrtend);
	wvrt_items[wvrt_index] = NULL;
	return wvrt_row;
}

// Retire the live suffix while retaining the original allocation for reuse.
void wvrt_array_truncate_at_span(wvrt_array *wvrtbuffer, uint32_t wvrtlength,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// Only a prefix of the current live extent can remain after truncation.
	if (wvrtlength > wvrtbuffer->wvrt_length) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "array truncation out of bounds");
	}
	wvrt_array_drop_range(wvrtbuffer, wvrtlength, wvrtbuffer->wvrt_length);
	wvrtbuffer->wvrt_length = wvrtlength;
	wvrtbuffer->wvrt_spare = 0;
}

// Check endpoint order before deriving either the byte offset or the length.
static bool wvrt_slice_range_valid(uint32_t wvrtlength, uint32_t wvrtstart, uint32_t wvrtend) {
	return wvrtstart <= wvrtend && wvrtend <= wvrtlength;
}

// Project checked element bounds onto a shared view's original storage.
static wvrt_slice wvrt_slice_subrange(wvrt_slice wvrtview, uint32_t wvrtstart, uint32_t wvrtend) {
	const unsigned char *wvrt_base = wvrtview.wvrt_items;
	if (wvrtstart != 0) { wvrt_base += (size_t)wvrtstart * wvrtview.wvrt_element_size; }
	return (wvrt_slice){wvrt_base, wvrtend - wvrtstart, wvrtview.wvrt_element_size};
}

// Prove byte multiplication and the complete address extent before deriving any view pointer.
static bool wvrt_view_storage_valid(const void *items, uint32_t length, size_t width) {
	if (length == 0) { return true; }
	// Zero-sized inline elements retain their logical count without consuming bytes.
	if (items == NULL || (width != 0 && (uintmax_t)length > SIZE_MAX / width)) { return false; }
	const size_t bytes = (size_t)length * width;
	return bytes <= UINTPTR_MAX - (uintptr_t)items;
}

// Check the complete original byte window before either qualified cursor factory calculates a pointer.
static void wvrt_native_byte_boundary(const void *items, uint32_t length, size_t width, uint32_t index,
	int32_t file, uint32_t start, uint32_t end) {
	// Bounds and the complete original byte extent precede every pointer calculation.
	if (index > length || width != 1 || !wvrt_view_storage_valid(items, length, 1)) {
		wvrt_trap_at_span(file, start, end, "native byte cursor index out of bounds");
	}
}

// Construct only an in-window readonly byte boundary, preserving null-backed empty storage.
const void *wvrt_native_byte_cursor(wvrt_slice source, uint32_t index,
	int32_t file, uint32_t start, uint32_t end) {
	wvrt_native_byte_boundary(source.wvrt_items, source.wvrt_length, source.wvrt_element_size, index,
		file, start, end);
	// Null-backed empty windows yield null at zero without even adding zero to a null pointer.
	if (source.wvrt_items == NULL) { return NULL; }
	return (const unsigned char *)source.wvrt_items + index;
}

// Reject negative and excessive native counts before subtracting the original checked offset.
uint32_t wvrt_native_span(uintmax_t count, uint32_t length, uint32_t offset,
	int32_t file, uint32_t start, uint32_t end) {
	// Negative counts convert above every representable descriptor length.
	if (offset > length || count > length - offset) {
		wvrt_trap_at_span(file, start, end, "native field count exceeds original backing");
	}
	return (uint32_t)count;
}

// Construct a readonly element boundary without changing original storage, alignment or lender identity.
const void *wvrt_native_array_cursor(wvrt_slice source, uint32_t index, size_t width, size_t alignment,
	int32_t file, uint32_t start, uint32_t end) {
	// Validate the full descriptor and multiplication before any pointer arithmetic.
	if (index > source.wvrt_length || width == 0 || alignment == 0 ||
		source.wvrt_element_size != width ||
		!wvrt_view_storage_valid(source.wvrt_items, source.wvrt_length, width) ||
		(source.wvrt_items != NULL && (uintptr_t)source.wvrt_items % alignment != 0)) {
		wvrt_trap_at_span(file, start, end, "native array cursor index out of bounds");
	}
	// Null-backed empty storage has no address arithmetic, including at the zero boundary.
	if (source.wvrt_items == NULL) { return NULL; }
	return (const unsigned char *)source.wvrt_items + (size_t)index * width;
}

// Preserve original mutable storage without casting away a readonly pointer qualification.
void *wvrt_native_mut_byte_cursor(wvrt_mut_slice source, uint32_t index,
	int32_t file, uint32_t start, uint32_t end) {
	wvrt_native_byte_boundary(source.wvrt_items, source.wvrt_length, source.wvrt_element_size, index,
		file, start, end);
	// An empty null-backed mutable window supplies no pointer arithmetic or pointee access.
	if (source.wvrt_items == NULL) { return NULL; }
	return (unsigned char *)source.wvrt_items + index;
}

// Retain the original byte loan without assuming an initialized typed object or reading padding.
void *wvrt_native_aligned_buffer(wvrt_mut_slice source, uint32_t index, size_t width, size_t alignment,
	int32_t file, uint32_t start, uint32_t end) {
	void *pointer = wvrt_native_mut_byte_cursor(source, index, file, start, end);
	// The byte boundary check makes subtraction safe even at the end of the source.
	if (!pointer || width > source.wvrt_length - index || !alignment || (uintptr_t)pointer % alignment) {
		wvrt_record_capacity_trap(file, start, end);
	}
	return pointer;
}

// Narrow a shared view only after proving the offset and extent fit.
wvrt_optional_slice wvrt_slice_try_exact(wvrt_slice view, uint32_t offset, uint32_t extent) {
	// Subtract first so a large offset or extent cannot overflow or form an invalid pointer.
	if (offset > view.wvrt_length || extent > view.wvrt_length - offset ||
		!wvrt_view_storage_valid(view.wvrt_items, view.wvrt_length, view.wvrt_element_size)) {
		return (wvrt_optional_slice){false, {NULL, 0, view.wvrt_element_size}};
	}
	return (wvrt_optional_slice){true, wvrt_slice_subrange(view, offset, offset + extent)};
}

// Extract a present shared view, including an empty one, at the written unwrap site.
wvrt_slice wvrt_slice_require_present_at_span(wvrt_optional_slice option, int32_t file, uint32_t start, uint32_t end) {
	// An absent payload cannot be exposed as an ordinary readable view.
	if (!option.wvrt_present) {
		wvrt_trap_at_span(file, start, end, "optional view is absent");
	}
	return option.wvrt_value;
}

// Form a shared view relative to the first byte and retain the seed's line diagnostic.
wvrt_slice wvrt_slice_range_u8(const void *wvrtitems, uint32_t wvrtlength,
	uint32_t wvrtstart, uint32_t wvrtend, wvrt_location wvrtsite) {
	// Reject an invalid range before any pointer arithmetic.
	if (!wvrt_slice_range_valid(wvrtlength, wvrtstart, wvrtend) ||
		!wvrt_view_storage_valid(wvrtitems, wvrtlength, sizeof(uint8_t))) {
		wvrt_trap(wvrtsite, "slice range out of bounds");
	}
	return wvrt_slice_subrange((wvrt_slice){wvrtitems, wvrtlength, sizeof(uint8_t)}, wvrtstart, wvrtend);
}

// Form a shared element range with a diagnostic at the original range expression.
wvrt_slice wvrt_slice_range_at_span(wvrt_slice wvrtview, uint32_t wvrtstart, uint32_t wvrtend,
	int32_t wvrtfile, uint32_t wvrtspan_start, uint32_t wvrtspan_end) {
	// Keep bounds failures ahead of pointer arithmetic and the callee.
	if (!wvrt_slice_range_valid(wvrtview.wvrt_length, wvrtstart, wvrtend) ||
		!wvrt_view_storage_valid(wvrtview.wvrt_items, wvrtview.wvrt_length, wvrtview.wvrt_element_size)) {
		wvrt_trap_at_span(wvrtfile, wvrtspan_start, wvrtspan_end, "slice range out of bounds");
	}
	return wvrt_slice_subrange(wvrtview, wvrtstart, wvrtend);
}

// Preserve the byte-range ABI and its unit element stride.
wvrt_slice wvrt_slice_range_u8_at_span(wvrt_slice wvrtview, uint32_t wvrtstart, uint32_t wvrtend,
	int32_t wvrtfile, uint32_t wvrtspan_start, uint32_t wvrtspan_end) {
	wvrtview.wvrt_element_size = sizeof(uint8_t);
	return wvrt_slice_range_at_span(wvrtview, wvrtstart, wvrtend, wvrtfile, wvrtspan_start, wvrtspan_end);
}

// Project checked element bounds onto a writable view's original storage.
static wvrt_mut_slice wvrt_mut_slice_subrange(wvrt_mut_slice wvrtview, uint32_t wvrtstart, uint32_t wvrtend) {
	unsigned char *wvrt_base = wvrtview.wvrt_items;
	if (wvrtstart != 0) { wvrt_base += (size_t)wvrtstart * wvrtview.wvrt_element_size; }
	return (wvrt_mut_slice){wvrt_base, wvrtend - wvrtstart, wvrtview.wvrt_element_size};
}

// Form a seed mutable view with a diagnostic at the range's original line.
wvrt_mut_slice wvrt_mut_slice_range_u8(void *wvrtitems, uint32_t wvrtlength,
	uint32_t wvrtstart, uint32_t wvrtend, wvrt_location wvrtsite) {
	// Do not derive an address before both endpoints have passed the bounds check.
	if (!wvrt_slice_range_valid(wvrtlength, wvrtstart, wvrtend) ||
		!wvrt_view_storage_valid(wvrtitems, wvrtlength, sizeof(uint8_t))) {
		wvrt_trap(wvrtsite, "slice range out of bounds");
	}
	return wvrt_mut_slice_subrange((wvrt_mut_slice){wvrtitems, wvrtlength, sizeof(uint8_t)}, wvrtstart, wvrtend);
}

// Form a writable element range with the original source span.
wvrt_mut_slice wvrt_mut_slice_range_at_span(wvrt_mut_slice wvrtview, uint32_t wvrtstart, uint32_t wvrtend,
	int32_t wvrtfile, uint32_t wvrtspan_start, uint32_t wvrtspan_end) {
	// Bounds failures precede pointer arithmetic and entry into the callee.
	if (!wvrt_slice_range_valid(wvrtview.wvrt_length, wvrtstart, wvrtend) ||
		!wvrt_view_storage_valid(wvrtview.wvrt_items, wvrtview.wvrt_length, wvrtview.wvrt_element_size)) {
		wvrt_trap_at_span(wvrtfile, wvrtspan_start, wvrtspan_end, "slice range out of bounds");
	}
	return wvrt_mut_slice_subrange(wvrtview, wvrtstart, wvrtend);
}

// Preserve the mutable byte-range ABI and its unit element stride.
wvrt_mut_slice wvrt_mut_slice_range_u8_at_span(wvrt_mut_slice wvrtview, uint32_t wvrtstart, uint32_t wvrtend,
	int32_t wvrtfile, uint32_t wvrtspan_start, uint32_t wvrtspan_end) {
	wvrtview.wvrt_element_size = sizeof(uint8_t);
	return wvrt_mut_slice_range_at_span(wvrtview, wvrtstart, wvrtend, wvrtfile, wvrtspan_start, wvrtspan_end);
}

// Check an element index against the exact unsigned slice length.
static bool wvrt_slice_index_valid(uint32_t wvrtlength, uint32_t wvrtindex) {
	return wvrtindex < wvrtlength;
}

// Validate the index before converting it to a native element offset.
size_t wvrt_slice_offset(uint32_t wvrtlength, uint32_t wvrtindex, wvrt_location wvrtsite) {
	// Negative indices and the one-past endpoint cannot name a byte.
	if (!wvrt_slice_index_valid(wvrtlength, wvrtindex)) {
		wvrt_trap(wvrtsite, "slice index out of bounds");
	}
	return (size_t)wvrtindex;
}

// Read one byte through a shared or mutable view of the original storage.
uint8_t wvrt_slice_load_u8(const void *wvrtitems, uint32_t wvrtlength, uint32_t wvrtindex,
	wvrt_location wvrtsite) {
	size_t wvrt_offset = wvrt_slice_offset(wvrtlength, wvrtindex, wvrtsite);
	return ((const uint8_t *)wvrtitems)[wvrt_offset];
}

// Check a Stage 2 index before deriving a backing storage address.
size_t wvrt_slice_offset_at_span(uint32_t wvrtlength, uint32_t wvrtindex,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// Preserve the span of the original access in the trap.
	if (!wvrt_slice_index_valid(wvrtlength, wvrtindex)) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "slice index out of bounds");
	}
	return (size_t)wvrtindex;
}

// Check a fixed-array index against its compile-time extent before access.
size_t wvrt_array_index_at_span(uint32_t wvrtlength, uint32_t wvrtindex,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// The original fixed-array access supplies the diagnostic span.
	if (!wvrt_slice_index_valid(wvrtlength, wvrtindex)) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "array index out of bounds");
	}
	return (size_t)wvrtindex;
}

// Read a byte from the original storage through a checked Stage 2 view.
uint8_t wvrt_slice_load_u8_at_span(wvrt_slice wvrtview, uint32_t wvrtindex,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	size_t wvrt_offset = wvrt_slice_offset_at_span(wvrtview.wvrt_length, wvrtindex, wvrtfile, wvrtstart, wvrtend);
	return ((const uint8_t *)wvrtview.wvrt_items)[wvrt_offset];
}

// Update the original storage after checking the mutable view's byte index.
void wvrt_slice_store_u8(void *wvrtitems, uint32_t wvrtlength, uint32_t wvrtindex,
	uint8_t wvrtvalue, wvrt_location wvrtsite) {
	size_t wvrt_offset = wvrt_slice_offset(wvrtlength, wvrtindex, wvrtsite);
	((uint8_t *)wvrtitems)[wvrt_offset] = wvrtvalue;
}

// Store through the caller's mutable view only after checking the signed index.
void wvrt_slice_store_u8_at_span(wvrt_mut_slice wvrtview, uint32_t wvrtindex, uint8_t wvrtvalue,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	size_t wvrt_offset = wvrt_slice_offset_at_span(wvrtview.wvrt_length, wvrtindex, wvrtfile, wvrtstart, wvrtend);
	((uint8_t *)wvrtview.wvrt_items)[wvrt_offset] = wvrtvalue;
}

// The seed and small built-in conversions check bounds in a common signed domain.
static bool wvrt_int_fits(int64_t wvrtvalue, int64_t wvrtmin, int64_t wvrtmax) {
	return wvrtmin <= wvrtvalue && wvrtvalue <= wvrtmax;
}

// Check an integer in the common signed domain before the caller casts it.
int64_t wvrt_int_convert(int64_t wvrtvalue, int64_t wvrtmin, int64_t wvrtmax,
	wvrt_location wvrtsite) {
	// Report Stage 1 failures in the seed's original filename and coordinate format.
	if (!wvrt_int_fits(wvrtvalue, wvrtmin, wvrtmax)) {
		wvrt_trap(wvrtsite, "integer conversion out of range");
	}
	return wvrtvalue;
}

// Report a Stage 2 integer conversion at its original span.
_Noreturn void wvrt_int_conversion_trap(int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "integer conversion out of range");
}

// Report a finite integer-to-float overflow at its original span.
_Noreturn void wvrt_float_conversion_trap(int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "floating conversion out of range");
}

// Check the exact byte view before touching any element.
const uint8_t *wvrt_integer_bytes(wvrt_slice wvrtview, int32_t wvrtwidth,
	bool wvrtvalid, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// The caller supplies the range admitted by the result type.
	if (!wvrtvalid || wvrtwidth < 0 || wvrtview.wvrt_length != (uint32_t)wvrtwidth ||
		wvrtview.wvrt_element_size != sizeof(uint8_t) || wvrtview.wvrt_items == NULL) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "integer byte width mismatch");
	}
	return wvrtview.wvrt_items;
}

// Assemble an exact-width byte view using unsigned arithmetic and unaligned byte reads.
uint64_t wvrt_int_from_bytes(wvrt_slice wvrtview, int32_t wvrtwidth, bool wvrtbigendian,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	const uint8_t *wvrtbytes = wvrt_integer_bytes(wvrtview, wvrtwidth, wvrtwidth >= 1 && wvrtwidth <= 8,
		wvrtfile, wvrtstart, wvrtend);
	uint64_t wvrtbits = 0;
	// Read the most significant byte first in either requested order.
	for (int32_t wvrtindex = 0; wvrtindex < wvrtwidth; ++wvrtindex) {
		int32_t wvrtoffset = wvrtbigendian ? wvrtindex : wvrtwidth - 1 - wvrtindex;
		wvrtbits = (wvrtbits << 8) | wvrtbytes[wvrtoffset];
	}
	return wvrtbits;
}

// Interpret two's complement without an out-of-range unsigned-to-signed cast.
int64_t wvrt_signed_from_bytes(wvrt_slice wvrtview, int32_t wvrtwidth, bool wvrtbigendian,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	uint64_t wvrtbits = wvrt_int_from_bytes(wvrtview, wvrtwidth, wvrtbigendian, wvrtfile, wvrtstart, wvrtend);
	uint64_t wvrtsign = UINT64_C(1) << (wvrtwidth * 8 - 1);
	// Positive encodings already fit the signed result type.
	if (wvrtbits < wvrtsign) {
		return (int64_t)wvrtbits;
	}
	return -INT64_C(1) - (int64_t)((wvrtsign - 1) - (wvrtbits - wvrtsign));
}

#ifdef WVRT_HAS_INT128
// Recover the signed 128-bit value using only representable signed casts.
wvrt_i128 wvrt_i128_from_wrapped_bits(wvrt_u128 wvrtbits) {
	const wvrt_u128 wvrtall = ~(wvrt_u128)0;
	if (wvrtbits <= (wvrtall >> 1)) { return (wvrt_i128)wvrtbits; }
	return -1 - (wvrt_i128)(wvrtall - wvrtbits);
}

// Assemble all sixteen bytes, including the high word, after the extent check.
wvrt_u128 wvrt_u128_from_bytes(wvrt_slice wvrtview, int32_t wvrtwidth, bool wvrtbigendian,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	const uint8_t *wvrtbytes = wvrt_integer_bytes(wvrtview, wvrtwidth, wvrtwidth == 16,
		wvrtfile, wvrtstart, wvrtend);
	wvrt_u128 wvrtbits = 0;
	// Read the bytes from the most significant end of the requested encoding.
	for (int32_t wvrtindex = 0; wvrtindex < wvrtwidth; ++wvrtindex) {
		int32_t wvrtoffset = wvrtbigendian ? wvrtindex : wvrtwidth - 1 - wvrtindex;
		wvrtbits = (wvrtbits << 8) | wvrtbytes[wvrtoffset];
	}
	return wvrtbits;
}

// Interpret a checked 16-byte representation as a signed integer.
wvrt_i128 wvrt_i128_from_bytes(wvrt_slice wvrtview, int32_t wvrtwidth, bool wvrtbigendian,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	return wvrt_i128_from_wrapped_bits(wvrt_u128_from_bytes(wvrtview, wvrtwidth, wvrtbigendian,
		wvrtfile, wvrtstart, wvrtend));
}
#endif

// Check Stage 2 conversions before the target-specific wrapper narrows the value.
static int64_t wvrt_int_at_span(int64_t wvrtvalue, int64_t wvrtmin, int64_t wvrtmax,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// Source identity and offsets describe the conversion in its original file.
	if (!wvrt_int_fits(wvrtvalue, wvrtmin, wvrtmax)) {
		wvrt_int_conversion_trap(wvrtfile, wvrtstart, wvrtend);
	}
	return wvrtvalue;
}

// Narrow to an unsigned byte only after checking its exact limits.
uint8_t wvrt_int_to_u8(int64_t wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	return (uint8_t)wvrt_int_at_span(wvrtvalue, 0, UINT8_MAX, wvrtfile, wvrtstart, wvrtend);
}

// Preserve all representable signed 32-bit values.
int32_t wvrt_int_to_i32(int64_t wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	return (int32_t)wvrt_int_at_span(wvrtvalue, INT32_MIN, INT32_MAX, wvrtfile, wvrtstart, wvrtend);
}

// Check unsigned 32-bit bounds in the wider signed domain.
uint32_t wvrt_int_to_u32(int64_t wvrtvalue, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	return (uint32_t)wvrt_int_at_span(wvrtvalue, 0, UINT32_MAX, wvrtfile, wvrtstart, wvrtend);
}

// Reduce the unsigned sum to its low 32 bits.
uint32_t wvrt_u32_add_wrapping(uint32_t wvrtleft, uint32_t wvrtright) {
	return (uint32_t)((uint64_t)wvrtleft + wvrtright);
}

// Reduce the unsigned difference to its low 32 bits.
uint32_t wvrt_u32_sub_wrapping(uint32_t wvrtleft, uint32_t wvrtright) {
	return (uint32_t)((uint64_t)wvrtleft - wvrtright);
}

// Use the Wove operand width even when the C shift widens the word.
static bool wvrt_valid_shift_count(int32_t wvrtcount, int32_t width) {
	return 0 <= wvrtcount && wvrtcount < width;
}

// Validate a seed shift count before it reaches the C shift.
int32_t wvrt_u32_shift_count(int32_t wvrtcount, wvrt_location wvrtsite) {
	if (!wvrt_valid_shift_count(wvrtcount, 32)) { wvrt_trap(wvrtsite, "shift count out of range"); }
	return wvrtcount;
}

// Validate a native shift count and keep the original file and span.
int32_t wvrt_shift_count_at_span(int32_t wvrtcount, int32_t width,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// Both signed and width failures point at the full shift operation.
	if (!wvrt_valid_shift_count(wvrtcount, width)) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "shift count out of range");
	}
	return wvrtcount;
}

// Check a native 32-bit word's shift count.
int32_t wvrt_u32_shift_count_at_span(int32_t wvrtcount, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	return wvrt_shift_count_at_span(wvrtcount, 32, wvrtfile, wvrtstart, wvrtend);
}

// Check a native 64-bit word's shift count.
int32_t wvrt_u64_shift_count_at_span(int32_t wvrtcount, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	return wvrt_shift_count_at_span(wvrtcount, 64, wvrtfile, wvrtstart, wvrtend);
}

// Mask to a declared width between eight and 64 bits.
static uint64_t wvrt_word_mask(int32_t width) {
	return UINT64_MAX >> (64 - width);
}

// Count leading zeros in the declared bits, guarding the builtin's zero case.
int32_t wvrt_clz(uint64_t value, int32_t width) {
	const uint64_t bits = value & wvrt_word_mask(width);
	const int32_t builtin_width = (int32_t)(sizeof(unsigned long long) * CHAR_BIT);
	return bits == 0 ? width : __builtin_clzll(bits) - (builtin_width - width);
}

// Count trailing zeros in the declared bits, including a whole zero word.
int32_t wvrt_ctz(uint64_t value, int32_t width) {
	const uint64_t bits = value & wvrt_word_mask(width);
	return bits == 0 ? width : __builtin_ctzll(bits);
}

// Count only the set bits in the declared width.
int32_t wvrt_popcnt(uint64_t value, int32_t width) {
	return __builtin_popcountll(value & wvrt_word_mask(width));
}

// The wide counters combine 64-bit halves on targets with the native ABI.
#ifdef WVRT_HAS_INT128
// Leading zeros cross into the low half only when the high half is zero.
int32_t wvrt_clz128(wvrt_u128 value) {
	const uint64_t high = (uint64_t)(value >> 64);
	return high == 0 ? 64 + wvrt_clz((uint64_t)value, 64) : wvrt_clz(high, 64);
}

// Trailing zeros cross into the high half only when the low half is zero.
int32_t wvrt_ctz128(wvrt_u128 value) {
	const uint64_t low = (uint64_t)value;
	return low == 0 ? 64 + wvrt_ctz((uint64_t)(value >> 64), 64) : wvrt_ctz(low, 64);
}

// Each half contributes independently to a wide population count.
int32_t wvrt_popcnt128(wvrt_u128 value) {
	return wvrt_popcnt((uint64_t)(value >> 64), 64) + wvrt_popcnt((uint64_t)value, 64);
}
#endif

#ifdef WVRT_HAS_INT256
// Count full zero limbs from the high end, then count within the first nonzero limb.
int32_t wvrt_clz256(wvrt_u256 value) {
	// A zero word reaches the full width without shifting by 256.
	for (int32_t shift = 192; shift >= 0; shift -= 64) {
		const uint64_t limb = (uint64_t)(value >> shift);
		if (limb != 0) { return 192 - shift + wvrt_clz(limb, 64); }
	}
	return 256;
}

// Count full zero limbs from the low end, then count within the first nonzero limb.
int32_t wvrt_ctz256(wvrt_u256 value) {
	// Each shift is the starting bit index of a real limb.
	for (int32_t shift = 0; shift < 256; shift += 64) {
		const uint64_t limb = (uint64_t)(value >> shift);
		if (limb != 0) { return shift + wvrt_ctz(limb, 64); }
	}
	return 256;
}

// Sum the population of every 64-bit limb of the unsigned representation.
int32_t wvrt_popcnt256(wvrt_u256 value) {
	return wvrt_popcnt((uint64_t)value, 64) + wvrt_popcnt((uint64_t)(value >> 64), 64)
		+ wvrt_popcnt((uint64_t)(value >> 128), 64) + wvrt_popcnt((uint64_t)(value >> 192), 64);
}
#endif

// Interpret already masked bits using only representable signed casts.
static int64_t wvrt_signed_word(uint64_t bits, uint64_t mask) {
	if (bits <= (mask >> 1)) { return (int64_t)bits; }
	return -INT64_C(1) - (int64_t)(mask - bits);
}

// Check the width before either rotation component can shift.
static void wvrt_rotate_count(int32_t wvrtcount, int32_t width,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// A failed rotation points at its count operand.
	if (!wvrt_valid_shift_count(wvrtcount, width)) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "rotate count out of range");
	}
}

// Rotate the exact-width bits and report invalid counts at the count operand.
uint64_t wvrt_rotate_at_span(uint64_t wvrtvalue, int32_t wvrtcount, bool wvrtright,
	int32_t width, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrt_rotate_count(wvrtcount, width, wvrtfile, wvrtstart, wvrtend);
	const uint64_t mask = wvrt_word_mask(width);
	const uint64_t bits = wvrtvalue & mask;
	if (wvrtcount == 0) { return bits; }
	const int32_t right = wvrtright ? wvrtcount : width - wvrtcount;
	return ((bits >> right) | (bits << (width - right))) & mask;
}

// Recover a signed result from the same rotated bit pattern.
int64_t wvrt_signed_rotate_at_span(int64_t wvrtvalue, int32_t wvrtcount, bool wvrtright,
	int32_t width, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	const uint64_t bits = wvrt_rotate_at_span((uint64_t)wvrtvalue, wvrtcount, wvrtright,
		width, wvrtfile, wvrtstart, wvrtend);
	return wvrt_signed_word(bits, wvrt_word_mask(width));
}

// Preserve the direct right-rotate entry for a full unsigned word.
uint64_t wvrt_u64_rotr_at_span(uint64_t wvrtvalue, int32_t wvrtcount,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	return wvrt_rotate_at_span(wvrtvalue, wvrtcount, true, 64, wvrtfile, wvrtstart, wvrtend);
}

// Interpret wrapped bits as a signed value using only in-range signed casts.
int32_t wvrt_i32_from_wrapped_bits(uint32_t wvrtbits) {
	if (wvrtbits <= INT32_MAX) { return (int32_t)wvrtbits; }
	return -1 - (int32_t)(UINT32_MAX - wvrtbits);
}

// Interpret a full two's-complement word using only in-range signed casts.
int64_t wvrt_i64_from_wrapped_bits(uint64_t wvrtbits) {
	if (wvrtbits <= (uint64_t)INT64_MAX) { return (int64_t)wvrtbits; }
	return -INT64_C(1) - (int64_t)(UINT64_MAX - wvrtbits);
}

// Shift an exact-width signed value using unsigned bits and in-range signed casts.
int64_t wvrt_signed_shift_at_span(int64_t wvrtvalue, int32_t wvrtcount, bool wvrtright,
	int32_t width, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrtcount = wvrt_shift_count_at_span(wvrtcount, width, wvrtfile, wvrtstart, wvrtend);
	// Reduce a left shift to its declared width before interpreting its sign bit.
	if (!wvrtright) {
		const uint64_t mask = wvrt_word_mask(width);
		const uint64_t bits = ((uint64_t)wvrtvalue << wvrtcount) & mask;
		return wvrt_signed_word(bits, mask);
	}
	// Shift the complemented magnitude to extend the sign of a negative word.
	if (wvrtvalue < 0) {
		const uint64_t inverted = (uint64_t)(-INT64_C(1) - wvrtvalue);
		return -INT64_C(1) - (int64_t)(inverted >> wvrtcount);
	}
	return (int64_t)((uint64_t)wvrtvalue >> wvrtcount);
}

// Preserve the direct 32-bit shift entry used by generated C.
int32_t wvrt_i32_shift_at_span(int32_t wvrtvalue, int32_t wvrtcount, bool wvrtright,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	return (int32_t)wvrt_signed_shift_at_span(wvrtvalue, wvrtcount, wvrtright, 32,
		wvrtfile, wvrtstart, wvrtend);
}

#ifdef WVRT_HAS_INT128
// Check a full-width unsigned shift before using the native unsigned operation.
wvrt_u128 wvrt_u128_shift_at_span(wvrt_u128 wvrtvalue, int32_t wvrtcount, bool wvrtright,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrtcount = wvrt_shift_count_at_span(wvrtcount, 128, wvrtfile, wvrtstart, wvrtend);
	return wvrtright ? wvrtvalue >> wvrtcount : wvrtvalue << wvrtcount;
}

// Shift unsigned bits and explicitly extend the sign of a negative right shift.
wvrt_i128 wvrt_i128_shift_at_span(wvrt_i128 wvrtvalue, int32_t wvrtcount, bool wvrtright,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrtcount = wvrt_shift_count_at_span(wvrtcount, 128, wvrtfile, wvrtstart, wvrtend);
	const wvrt_u128 wvrtbits = (wvrt_u128)wvrtvalue;
	if (!wvrtright) { return wvrt_i128_from_wrapped_bits(wvrtbits << wvrtcount); }
	if (wvrtvalue < 0) { return wvrt_i128_from_wrapped_bits(~(~wvrtbits >> wvrtcount)); }
	return (wvrt_i128)(wvrtbits >> wvrtcount);
}

// Rotate every bit in the native 128-bit unsigned representation.
wvrt_u128 wvrt_u128_rotate_at_span(wvrt_u128 wvrtvalue, int32_t wvrtcount, bool wvrtright,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrt_rotate_count(wvrtcount, 128, wvrtfile, wvrtstart, wvrtend);
	if (wvrtcount == 0) { return wvrtvalue; }
	const int32_t right = wvrtright ? wvrtcount : 128 - wvrtcount;
	return (wvrtvalue >> right) | (wvrtvalue << (128 - right));
}

// Return the rotated bit pattern as a value of the original signed type.
wvrt_i128 wvrt_i128_rotate_at_span(wvrt_i128 wvrtvalue, int32_t wvrtcount, bool wvrtright,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	return wvrt_i128_from_wrapped_bits(wvrt_u128_rotate_at_span((wvrt_u128)wvrtvalue,
		wvrtcount, wvrtright, wvrtfile, wvrtstart, wvrtend));
}
#endif

#ifdef WVRT_HAS_INT256
// Check the count before shifting the full unsigned representation.
wvrt_u256 wvrt_u256_shift_at_span(wvrt_u256 wvrtvalue, int32_t wvrtcount, bool wvrtright,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrtcount = wvrt_shift_count_at_span(wvrtcount, 256, wvrtfile, wvrtstart, wvrtend);
	return wvrtright ? wvrtvalue >> wvrtcount : wvrtvalue << wvrtcount;
}

// Shift in the unsigned domain and restore sign extension on a negative right shift.
wvrt_i256 wvrt_i256_shift_at_span(wvrt_i256 wvrtvalue, int32_t wvrtcount, bool wvrtright,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrtcount = wvrt_shift_count_at_span(wvrtcount, 256, wvrtfile, wvrtstart, wvrtend);
	const wvrt_u256 bits = (wvrt_u256)wvrtvalue;
	if (!wvrtright) { return wvrt_i256_from_wrapped_bits(bits << wvrtcount); }
	if (wvrtvalue < 0) { return wvrt_i256_from_wrapped_bits(~(~bits >> wvrtcount)); }
	return (wvrt_i256)(bits >> wvrtcount);
}

// Rotate an unsigned 256-bit pattern with both component shifts below the width.
wvrt_u256 wvrt_u256_rotate_at_span(wvrt_u256 wvrtvalue, int32_t wvrtcount, bool wvrtright,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrt_rotate_count(wvrtcount, 256, wvrtfile, wvrtstart, wvrtend);
	if (wvrtcount == 0) { return wvrtvalue; }
	const int32_t right = wvrtright ? wvrtcount : 256 - wvrtcount;
	return (wvrtvalue >> right) | (wvrtvalue << (256 - right));
}

// Interpret the rotated pattern as the exact signed word.
wvrt_i256 wvrt_i256_rotate_at_span(wvrt_i256 wvrtvalue, int32_t wvrtcount, bool wvrtright,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	return wvrt_i256_from_wrapped_bits(wvrt_u256_rotate_at_span((wvrt_u256)wvrtvalue,
		wvrtcount, wvrtright, wvrtfile, wvrtstart, wvrtend));
}
#endif

// Add in the modulo domain and return the corresponding signed value.
int32_t wvrt_i32_add_wrapping(int32_t wvrtleft, int32_t wvrtright) {
	return wvrt_i32_from_wrapped_bits(wvrt_u32_add_wrapping((uint32_t)wvrtleft, (uint32_t)wvrtright));
}

// Subtract in the modulo domain and return the corresponding signed value.
int32_t wvrt_i32_sub_wrapping(int32_t wvrtleft, int32_t wvrtright) {
	return wvrt_i32_from_wrapped_bits(wvrt_u32_sub_wrapping((uint32_t)wvrtleft, (uint32_t)wvrtright));
}

// Report integer arithmetic overflow at the checked source operation.
_Noreturn void wvrt_int_arithmetic_trap(int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, "integer arithmetic overflow");
}

static const char wvrt_division_by_zero[] = "division by zero";

// Report the reason checked division failed at its original operation.
_Noreturn void wvrt_int_division_trap(bool wvrtzero, int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	// Remainder and quotient share the zero-divisor diagnostic.
	if (wvrtzero) {
		wvrt_trap_at_span(wvrtfile, wvrtstart, wvrtend, wvrt_division_by_zero);
	}
	wvrt_int_arithmetic_trap(wvrtfile, wvrtstart, wvrtend);
}

// Use the native unsigned division guard with the seed's file and line location.
uint32_t wvrt_u32_divide(uint32_t wvrtleft, uint32_t wvrtright, bool wvrtremainder, wvrt_location wvrtsite) {
	uint32_t wvrt_result;
	// For unsigned operands the only failure is a zero divisor.
	if (!wvrt_int_try_divide(wvrtleft, wvrtright, &wvrt_result, wvrtremainder)) {
		wvrt_trap(wvrtsite, wvrt_division_by_zero);
	}
	return wvrt_result;
}

// Keep the existing i32 call entry while using the same guarded operation as other widths.
int32_t wvrt_i32_divide_at_span(int32_t wvrtleft, int32_t wvrtright, bool wvrtremainder,
	int32_t wvrtfile, uint32_t wvrtstart, uint32_t wvrtend) {
	return wvrt_int_divide_at_span(int32_t, wvrtleft, wvrtright, wvrtremainder, wvrtfile, wvrtstart, wvrtend);
}
