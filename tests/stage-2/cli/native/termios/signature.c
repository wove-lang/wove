// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <termios.h>
#include <unistd.h>

_Static_assert(_Generic(&tcdrain, int (*)(int): 1, default: 0), "tcdrain signature");
_Static_assert(_Generic(&tcflow, int (*)(int, int): 1, default: 0), "tcflow signature");
_Static_assert(_Generic(&tcflush, int (*)(int, int): 1, default: 0), "tcflush signature");
_Static_assert(_Generic(&tcsendbreak, int (*)(int, int): 1, default: 0), "tcsendbreak signature");

#if defined(__APPLE__) || defined(__USE_XOPEN_EXTENDED) || defined(__USE_XOPEN2K8)
_Static_assert(_Generic(&tcgetsid, pid_t (*)(int): 1, default: 0), "canonical pid_t result");
enum { FIXTURE_TCGETSID_VISIBLE = 1 };
#else
enum { FIXTURE_TCGETSID_VISIBLE = 0 };
#endif

_Static_assert(_Generic((TCOOFF), int: 1, default: 0), "TCOOFF type");
_Static_assert(_Generic((TCOON), int: 1, default: 0), "TCOON type");
_Static_assert(_Generic((TCIOFF), int: 1, default: 0), "TCIOFF type");
_Static_assert(_Generic((TCION), int: 1, default: 0), "TCION type");
_Static_assert(_Generic((TCIFLUSH), int: 1, default: 0), "TCIFLUSH type");
_Static_assert(_Generic((TCOFLUSH), int: 1, default: 0), "TCOFLUSH type");
_Static_assert(_Generic((TCIOFLUSH), int: 1, default: 0), "TCIOFLUSH type");

enum FixtureSelectors {
	FIXTURE_TCOOFF = TCOOFF,
	FIXTURE_TCOON = TCOON,
	FIXTURE_TCIOFF = TCIOFF,
	FIXTURE_TCION = TCION,
	FIXTURE_TCIFLUSH = TCIFLUSH,
	FIXTURE_TCOFLUSH = TCOFLUSH,
	FIXTURE_TCIOFLUSH = TCIOFLUSH
};
