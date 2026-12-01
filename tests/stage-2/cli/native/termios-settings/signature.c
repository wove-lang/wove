// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <termios.h>

_Static_assert(_Generic(&cfgetispeed, speed_t (*)(const struct termios *): 1, default: 0), "cfgetispeed");
_Static_assert(_Generic(&cfgetospeed, speed_t (*)(const struct termios *): 1, default: 0), "cfgetospeed");
_Static_assert(_Generic(&cfsetispeed, int (*)(struct termios *, speed_t): 1, default: 0), "cfsetispeed");
_Static_assert(_Generic(&cfsetospeed, int (*)(struct termios *, speed_t): 1, default: 0), "cfsetospeed");
_Static_assert(_Generic(&tcgetattr, int (*)(int, struct termios *): 1, default: 0), "tcgetattr");
_Static_assert(_Generic(&tcsetattr, int (*)(int, int, const struct termios *): 1, default: 0), "tcsetattr");
_Static_assert(_Generic(((struct termios *)0)->c_iflag, tcflag_t: 1, default: 0), "input flags");
_Static_assert(_Generic(((struct termios *)0)->c_oflag, tcflag_t: 1, default: 0), "output flags");
_Static_assert(_Generic(((struct termios *)0)->c_cflag, tcflag_t: 1, default: 0), "control flags");
_Static_assert(_Generic(((struct termios *)0)->c_lflag, tcflag_t: 1, default: 0), "local flags");
_Static_assert(_Generic(((struct termios *)0)->c_ispeed, speed_t: 1, default: 0), "input speed storage");
_Static_assert(_Generic(((struct termios *)0)->c_ospeed, speed_t: 1, default: 0), "output speed storage");
_Static_assert(_Generic(((struct termios *)0)->c_cc[0], cc_t: 1, default: 0), "native character");
_Static_assert(sizeof(((struct termios *)0)->c_cc) == NCCS * sizeof(cc_t), "native character extent");

#if (defined(__APPLE__) && (!defined(_POSIX_C_SOURCE) || defined(_DARWIN_C_SOURCE))) || defined(__USE_MISC)
_Static_assert(_Generic(&cfsetspeed, int (*)(struct termios *, speed_t): 1, default: 0), "cfsetspeed");
_Static_assert(_Generic(&cfmakeraw, void (*)(struct termios *): 1, default: 0), "cfmakeraw");
enum { FIXTURE_CFSETSPEED_VISIBLE = 1, FIXTURE_CFMAKERAW_VISIBLE = 1 };
#else
enum { FIXTURE_CFSETSPEED_VISIBLE = 0, FIXTURE_CFMAKERAW_VISIBLE = 0 };
#endif

enum { FIXTURE_B0 = B0, FIXTURE_B9600 = B9600, FIXTURE_TCSANOW = TCSANOW,
	FIXTURE_TCSADRAIN = TCSADRAIN, FIXTURE_TCSAFLUSH = TCSAFLUSH, FIXTURE_NCCS = NCCS };
