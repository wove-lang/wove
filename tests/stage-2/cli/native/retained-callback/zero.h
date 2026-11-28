/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#if defined(WOVE_UNPROTOTYPED_CALLBACK)
typedef void (*FixtureEmptyCallback)();
#else
typedef void (*FixtureEmptyCallback)(void);
#endif

static FixtureEmptyCallback volatile fixture_saved_callback;
static int fixture_marker;

/* Save the zero-argument callback for an invocation after the bridge returns. */
static inline int fixture_register(FixtureEmptyCallback callback) {
	fixture_saved_callback = callback;
	return 11;
}

/* Record an observable result from a void callback. */
static inline void fixture_record(int marker) {
	fixture_marker = marker;
}

/* Invoke the saved callback after registration and return its observation. */
static inline int fixture_invoke(void) {
	FixtureEmptyCallback callback = fixture_saved_callback;
	/* An unregistered callback cannot record a value. */
	if (callback != 0)
		callback();
	return fixture_marker;
}
