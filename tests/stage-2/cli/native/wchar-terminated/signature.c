// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stddef.h>
#include <wchar.h>

#if WOVE_TEST_UNARY
typedef size_t (*fixture_signature)(const wchar_t *);
#elif WOVE_TEST_SIZE
typedef size_t (*fixture_signature)(const wchar_t *, const wchar_t *);
#else
typedef int (*fixture_signature)(const wchar_t *, const wchar_t *);
#endif
_Static_assert(_Generic(&(WOVE_TEST_MEMBER), fixture_signature: 1, default: 0), "exact native wide query signature");

// Keep this SDK witness usable in either syntax or native compile/link checks.
int main(void) { return 0; }
