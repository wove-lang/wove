// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_OPTIONAL_VIEW_PRESENCE_H
#define WOVE_OPTIONAL_VIEW_PRESENCE_H

#include "wove_runtime.h"

// Check the explicit optional ABI and its empty, present, and rejected windows.
static inline int32_t check_optional_view_presence(void) {
	const int32_t values[] = {7, 19, 23};
	const wvrt_slice view = {values, 3, sizeof values[0]};
	const wvrt_optional_slice present = wvrt_slice_try_exact(view, 1, 2);
	// A present view retains the element stride and original storage identity.
	if (!present.wvrt_present || present.wvrt_value.wvrt_items != values + 1 ||
		present.wvrt_value.wvrt_length != 2 || present.wvrt_value.wvrt_element_size != sizeof values[0]) {
		return 1;
	}
	const wvrt_optional_slice empty = wvrt_slice_try_exact(view, 3, 0);
	// A one-past empty view remains present, unlike an empty request past the end.
	if (!empty.wvrt_present || empty.wvrt_value.wvrt_items != values + 3 ||
		empty.wvrt_value.wvrt_length != 0 || wvrt_slice_try_exact(view, 4, 0).wvrt_present) {
		return 2;
	}
	// Oversized operands fail before adding offsets or deriving a payload pointer.
	if (wvrt_slice_try_exact(view, INT32_MAX, 0).wvrt_present ||
		wvrt_slice_try_exact(view, 2, INT32_MAX).wvrt_present) {
		return 3;
	}
	const wvrt_slice unwrapped = wvrt_slice_require_present_at_span(present, 0, 0, 0);
	return ((const int32_t *)unwrapped.wvrt_items)[0] + ((const int32_t *)unwrapped.wvrt_items)[1];
}

#endif
