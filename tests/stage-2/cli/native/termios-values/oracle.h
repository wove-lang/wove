// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_TEST_TERMIOS_VALUES_ORACLE_H
#define WOVE_TEST_TERMIOS_VALUES_ORACLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <termios.h>

// Compare one baud selector with its independently evaluated native header expression.
static inline bool fixture_baud(uint32_t index, speed_t value)
{
	static const speed_t native[] = {
		B50, B75, B110, B134, B150, B200, B300, B600, B1200, B1800, B2400, B4800, B19200, B38400,
	};
	return index < sizeof(native) / sizeof(native[0]) && value == native[index];
}

// Compare one input selector with its independently evaluated native header expression.
static inline bool fixture_input(uint32_t index, tcflag_t value)
{
	static const tcflag_t native[] = {
		IGNBRK, BRKINT, IGNPAR, PARMRK, INPCK, ISTRIP, INLCR, IGNCR, ICRNL, IXON, IXOFF, IXANY,
	};
	return index < sizeof(native) / sizeof(native[0]) && value == native[index];
}

// Compare one output selector with its independently evaluated native header expression.
static inline bool fixture_output(uint32_t index, tcflag_t value)
{
	static const tcflag_t native[] = {
		OPOST, ONLCR, OCRNL, ONOCR, ONLRET, OFILL, OFDEL, VTDLY, VT0, VT1,
	};
	return index < sizeof(native) / sizeof(native[0]) && value == native[index];
}

// Compare one control selector with its independently evaluated native header expression.
static inline bool fixture_control(uint32_t index, tcflag_t value)
{
	static const tcflag_t native[] = {
		CSIZE, CS5, CS6, CS7, CS8, CSTOPB, CREAD, PARENB, PARODD, HUPCL, CLOCAL,
	};
	return index < sizeof(native) / sizeof(native[0]) && value == native[index];
}

// Compare one local selector with its independently evaluated native header expression.
static inline bool fixture_local(uint32_t index, tcflag_t value)
{
	static const tcflag_t native[] = {
		ECHO, ECHOE, ECHOK, ECHONL, ICANON, IEXTEN, ISIG, NOFLSH, TOSTOP,
	};
	return index < sizeof(native) / sizeof(native[0]) && value == native[index];
}

// Compare one index selector with its independently evaluated native header expression.
static inline bool fixture_index(uint32_t index, int32_t value)
{
	static const int32_t native[] = {
		VEOF, VEOL, VERASE, VINTR, VKILL, VMIN, VQUIT, VSTART, VSTOP, VSUSP, VTIME,
	};
	return index < sizeof(native) / sizeof(native[0]) && value == native[index];
}

#if defined(NLDLY) && defined(NL0) && defined(NL1) && defined(CRDLY) && defined(CR0) && defined(CR1) && defined(CR2) && defined(CR3) && defined(TABDLY) && defined(TAB0) && defined(TAB1) && defined(TAB2) && defined(TAB3) && defined(BSDLY) && defined(BS0) && defined(BS1) && defined(FFDLY) && defined(FF0) && defined(FF1)
// Compare each selected X/Open delay expression without substituting a common encoding.
static inline bool fixture_delays(uint32_t index, tcflag_t value)
{
	static const tcflag_t native[] = {
		NLDLY, NL0, NL1, CRDLY, CR0, CR1, CR2, CR3, TABDLY, TAB0, TAB1, TAB2, TAB3, BSDLY, BS0, BS1, FFDLY, FF0, FF1,
	};
	return index < sizeof(native) / sizeof(native[0]) && value == native[index];
}
#endif

#endif
