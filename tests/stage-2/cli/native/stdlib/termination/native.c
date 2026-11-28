/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#include <stdlib.h>

#include "trace.h"

_Static_assert(_Generic(&abort, void (*)(void): 1, default: 0), "abort");
_Static_assert(_Generic(&exit, void (*)(int): 1, default: 0), "exit");
_Static_assert(_Generic(&_Exit, void (*)(int): 1, default: 0), "_Exit");
_Static_assert(_Generic(&quick_exit, void (*)(int): 1, default: 0), "quick_exit");
_Static_assert(_Generic(&atexit, int (*)(void (*)(void)): 1, default: 0), "atexit");
_Static_assert(_Generic(&at_quick_exit, int (*)(void (*)(void)): 1, default: 0), "at_quick_exit");

/* Record the first normal-exit callback. */
static void normal_first(void) { fixture_trace('A'); }

/* Record the second normal-exit callback. */
static void normal_second(void) { fixture_trace('B'); }

/* Record the first quick-exit callback. */
static void quick_first(void) { fixture_trace('Q'); }

/* Record the second quick-exit callback. */
static void quick_second(void) { fixture_trace('R'); }

/* Register both callback groups before invoking the selected native exit path. */
int main(int argc, char **argv) {
	if (argc != 2)
		return 1;
	if (argv[1][0] == '\0' || argv[1][1] != '\0')
		return 2;
	/* Registration must finish before any exit trace is written. */
	if (atexit(normal_first) || atexit(normal_second) ||
		at_quick_exit(quick_first) || at_quick_exit(quick_second))
		return 3;
	fixture_trace('P');
	/* Each isolated process calls exactly one termination API. */
	switch (argv[1][0]) {
	case 'n': exit(37);
	case 'i': _Exit(73);
	case 'q': quick_exit(121);
	case 'a': abort();
	default: return 4;
	}
}
