// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "user.h"
#include <stdint.h>
#include <stddef.h>

#include <errno.h>
static int observed_errno;
// Save the native invalid-descriptor listening result and errno together.
static inline int fixture_listen(void) { errno = 0; int value = listen(-1, 1); observed_errno = errno; return value; }
// Some local socket implementations do not support out-of-band marks.
static inline int fixture_sockatmark(int descriptor) { errno = 0; int value = sockatmark(descriptor); observed_errno = errno; return value; }
// Save the native invalid-descriptor shutdown result and errno together.
static inline int fixture_shutdown(void) { errno = 0; int value = shutdown(-1, SHUT_RDWR); observed_errno = errno; return value; }
// Read the errno saved immediately after the independent native operation.
static inline int fixture_errno(void) { return observed_errno; }

// Return the one-based position of the first incorrectly bound socket constant.
static inline int32_t fixture_constants(const int32_t *values)
{
	static const int32_t native[] = {
		AF_UNSPEC, AF_UNIX, AF_LOCAL, AF_INET, AF_INET6,
		PF_UNSPEC, PF_UNIX, PF_LOCAL, PF_INET, PF_INET6,
		SOCK_STREAM, SOCK_DGRAM, SOCK_RAW, SOCK_SEQPACKET, SOCK_RDM,
		SOL_SOCKET, SO_REUSEADDR, SO_REUSEPORT, SO_KEEPALIVE, SO_BROADCAST, SO_ERROR, SO_TYPE,
		SHUT_RD, SHUT_WR, SHUT_RDWR, MSG_PEEK, MSG_WAITALL, MSG_DONTWAIT,
		MSG_CTRUNC, MSG_DONTROUTE, SCM_RIGHTS, SOMAXCONN, SO_RCVBUF, SO_SNDTIMEO,
	};
	_Static_assert(sizeof native / sizeof *native == 34, "match the Wove array extent");
	// Keep target-specific encodings and aliases in the native header.
	for (size_t i = 0; i < sizeof native / sizeof *native; ++i) {
		if (values[i] != native[i])
			return (int32_t)i + 1;
	}
	return 0;
}

#ifdef __linux__
// Capture the native errno policy independently. glibc can restore the incoming value.
static inline int fixture_isfdtype(int type) { errno = EINVAL; int value = isfdtype(-1, type); observed_errno = errno; return value; }

// Darwin does not expose these two socket creation flags.
static inline int32_t fixture_flags(int32_t cloexec, int32_t nonblock)
{
	return cloexec != SOCK_CLOEXEC ? 29 : nonblock != SOCK_NONBLOCK ? 30 : 0;
}
#endif
