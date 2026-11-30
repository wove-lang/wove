// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stddef.h>
#include <wchar.h>

// One checked-in witness covers the length and comparison forms independently of availability.
#if WOVE_TEST_LENGTH
typedef size_t (*fixture_signature)(const wchar_t *, size_t);
#else
typedef int (*fixture_signature)(const wchar_t *, const wchar_t *, size_t);
#endif
_Static_assert(_Generic(&(WOVE_TEST_MEMBER), fixture_signature: 1, default: 0),
	"bounded wide function must preserve wchar_t, size_t and its scalar result");

// Keep strict syntax checks in an ordinary C translation unit.
int main(void) { return 0; }
