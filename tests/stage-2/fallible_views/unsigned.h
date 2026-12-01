// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_UNSIGNED_VIEW_BOUNDS_H
#define WOVE_UNSIGNED_VIEW_BOUNDS_H

#define WVRT_C_EXPORT_VIEWS
#include "wove_runtime.h"
#undef WVRT_C_EXPORT_VIEWS

_Static_assert(_Generic(((wvrt_slice *)0)->wvrt_length, uint32_t: 1, default: 0), "unsigned view length");
_Static_assert(_Generic(((wvrt_array *)0)->wvrt_capacity, uint32_t: 1, default: 0), "unsigned array capacity");
_Static_assert(_Generic(((wvrt_c_export_view *)0)->wvrt_exact_count, uint32_t: 1, default: 0), "unsigned exact count");

// Exercise the full count domain and overflow guards without allocating or visiting a huge array.
static inline int32_t check_unsigned_view_bounds(void) {
	const uint8_t anchor = 0;
	const wvrt_slice logical = {&anchor, UINT32_MAX, 0};
	const wvrt_optional_slice all = wvrt_slice_try_exact(logical, 0, UINT32_MAX);
	const wvrt_optional_slice empty = wvrt_slice_try_exact(logical, UINT32_MAX, 0);
	// Native bridge reduction keeps the high bit and detects the next mathematical count.
	if (WVRT_INTEGER_EXTENT(UINT32_MAX) != UINT32_MAX ||
		WVRT_INTEGER_EXTENT((uint64_t)UINT32_MAX + 1) != (int64_t)UINT32_MAX + 1 ||
		WVRT_INTEGER_EXTENT(-1) != -1) {
		return 7;
	}
	const wvrt_slice byte_domain = {&anchor, UINT32_MAX, 1};
	wvrt_check_c_bytes_native(byte_domain, 1u, UINT32_MAX, 0, 0, 0);
	wvrt_check_c_array_native(byte_domain, 1, UINT32_MAX, 0, 0, 0);
	// Neither UINT32_MAX nor zero payload lengths encode absence.
	if (!all.wvrt_present || all.wvrt_value.wvrt_length != UINT32_MAX ||
		!empty.wvrt_present || empty.wvrt_value.wvrt_length != 0 ||
		wvrt_slice_try_exact(logical, UINT32_MAX, 1).wvrt_present) {
		return 1;
	}
	const wvrt_slice overflowing = {&anchor, UINT32_MAX, SIZE_MAX};
	// Reject unrepresentable bytes before multiplication, pointer addition, or allocation.
	if (wvrt_slice_try_exact(overflowing, 0, 0).wvrt_present ||
		wvrt_array_try_new(UINT32_MAX, SIZE_MAX, 1) != NULL) {
		return 2;
	}
	wvrt_array full = {.wvrt_length = UINT32_MAX, .wvrt_element_size = 1,
		.wvrt_capacity = UINT32_MAX, .wvrt_element_alignment = 1};
	// Overflow must fail before touching the deliberately absent backing allocation.
	if (wvrt_array_try_push(&full, &anchor) ||
		wvrt_array_try_extend(&full, (wvrt_slice){&anchor, 1, 1}) ||
		wvrt_array_index_at_span(UINT32_MAX, UINT32_MAX - 1, 0, 0, 0) != UINT32_MAX - 1) {
		return 3;
	}
	wvrt_c_export_view exported = {.wvrt_count = 0, .wvrt_width = 1,
		.wvrt_alignment = 1, .wvrt_exact_count = UINT32_MAX, .wvrt_has_exact_count = true};
	// An exact full-width count is a real constraint, while its separate flag can disable it.
	if (wvrt_c_export_validate(&exported, 1, NULL, 0, 0) != 1) { return 4; }
	exported.wvrt_has_exact_count = false;
	if (wvrt_c_export_validate(&exported, 1, NULL, 0, 0) != 0) { return 5; }
#if SIZE_MAX > UINT32_MAX
	exported.wvrt_items = &anchor;
	exported.wvrt_count = (size_t)UINT32_MAX + 1;
	// Native size_t remains wide and is checked before constructing a Wove view.
	if (wvrt_c_export_validate(&exported, 1, NULL, 0, 0) != 1) { return 6; }
#endif
	return 42;
}

#endif
