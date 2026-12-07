// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <time.h>
#include <stdbool.h>

// Preserve the native unavailable sentinel without selecting an integer width or signedness.
static inline clock_t fixture_clock_error(void) { return (clock_t)-1; }

// Recognize the same native sentinel after its round trip through canonical ClockTicks.
static inline bool fixture_clock_is_error(clock_t value) { return value == (clock_t)-1; }

// Compare the declared native tick scale as a value, without inspecting the macro's source or type spelling.
static inline bool fixture_clock_rate(clock_t value) { return value == (clock_t)CLOCKS_PER_SEC && value > 0; }

// Bracket Wove's ordinary clock call with direct native samples from the same clock.
static inline clock_t fixture_clock_read(void) { return clock(); }

// Compare native tick ordering while preserving unavailable and wrapping counter behavior.
static inline bool fixture_clock_between(clock_t before, clock_t value, clock_t after) {
	// Native clock unavailability is a valid result, rather than a guessed negative integer failure.
	if (before == (clock_t)-1 || value == (clock_t)-1 || after == (clock_t)-1) {
		return true;
	}
	// Avoid differences that could overflow the native signed representation.
	if (before <= after) {
		return before <= value && value <= after;
	}
	return before <= value || value <= after;
}
