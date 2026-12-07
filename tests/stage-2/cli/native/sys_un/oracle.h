/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_SYS_UN_ORACLE_H
#define WOVE_SYS_UN_ORACLE_H
#include <stdbool.h>
#include <stdint.h>
#include <sys/socket.h>
#include <sys/un.h>

/* Return the selected target's actual inline pathname capacity. */
static inline uint32_t fixture_un_capacity(void) {
	return (uint32_t)(sizeof(((struct sockaddr_un *)0)->sun_path) /
		sizeof(((struct sockaddr_un *)0)->sun_path[0]));
}

/* Preserve the native family representation without opening a socket. */
static inline sa_family_t fixture_un_family(void) {
	return (sa_family_t)AF_UNIX;
}

/* Supply a native char while keeping its signedness under Clang's authority. */
static inline char fixture_un_char(int32_t value) {
	return (char)value;
}

/* Fill a terminated short pathname and exercise the last in-bounds byte separately. */
static inline char fixture_un_byte(uint32_t index) {
	/* The short pathname fits the real fixed native field on supported targets. */
	if (index < 3) {
		return "wov"[index];
	}
	/* The final sentinel proves capacity without changing the earlier NUL terminator. */
	if (index == fixture_un_capacity() - 1) {
		return 'z';
	}
	return 0;
}

/* Check actual native fields and every path byte after Wove mutation or whole-object copy. */
static inline bool fixture_un_matches(const struct sockaddr_un *address,
		uint32_t count, int32_t changed) {
	/* Compare semantic native storage rather than unspecified struct padding. */
	if (count != fixture_un_capacity() || address->sun_family != fixture_un_family()) {
		return false;
	}
	/* Whole-object construction initializes optional native storage too. */
#if defined(__APPLE__)
	if (address->sun_len != 0) {
		return false;
	}
#endif
	/* No foreign text is inspected; these are ordinary native consumer reads. */
	for (uint32_t index = 0; index < count; ++index) {
		const char expected = changed && index == 0 ? 'x' : fixture_un_byte(index);
		/* A copied object keeps its original path after another object changes. */
		if (address->sun_path[index] != expected) {
			return false;
		}
	}
	return true;
}

/* Supply an actual native value for the optional BSD length field. */
static inline unsigned char fixture_un_length(void) {
	return (unsigned char)sizeof(struct sockaddr_un);
}

/* Read an optional native field only in the platform's explicit positive fixture. */
static inline bool fixture_un_length_matches(const struct sockaddr_un *address,
		unsigned char length) {
#if defined(__APPLE__)
	return address->sun_len == length && length == fixture_un_length();
#else
	(void)address;
	(void)length;
	return false;
#endif
}
#endif
