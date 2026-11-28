/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#include <stdint.h>

#if defined(WOVE_UNPROTOTYPED_CALLBACK)
typedef int32_t (*FixtureCallback)();
#else
typedef int32_t (*FixtureCallback)(int32_t, uint32_t);
#endif

static FixtureCallback volatile fixture_saved_callback;

/* Save the pointer independently of the caller's frame and return native status. */
static inline int32_t fixture_register(int32_t marker, FixtureCallback callback) {
	fixture_saved_callback = callback;
	return marker;
}

/* Exercise the saved code and both C argument types after registration returns. */
static inline int32_t fixture_invoke(int32_t first, uint32_t second) {
	FixtureCallback callback = fixture_saved_callback;
	return callback == 0 ? -1 : callback(first, second);
}
