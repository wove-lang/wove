// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "user.h"
#include <stddef.h>
#include <stdint.h>

// Compute the platform's priority mask independently of Wove's macro argument path.
static inline int fixture_mask(void) { return LOG_MASK(LOG_ERR); }
// Compute the platform's inclusive mask independently of Wove's macro argument path.
static inline int fixture_upto(void) { return LOG_UPTO(LOG_ERR); }

// Report the one-based index of the first incorrectly bound constant.
static inline int32_t fixture_constants(const int32_t *values)
{
	static const int32_t native[] = {
		LOG_EMERG, LOG_ALERT, LOG_CRIT, LOG_ERR, LOG_WARNING, LOG_NOTICE, LOG_INFO, LOG_DEBUG,
		LOG_KERN, LOG_USER, LOG_MAIL, LOG_DAEMON, LOG_AUTH, LOG_SYSLOG, LOG_LPR, LOG_NEWS,
		LOG_UUCP, LOG_CRON, LOG_AUTHPRIV, LOG_FTP,
		LOG_LOCAL0, LOG_LOCAL1, LOG_LOCAL2, LOG_LOCAL3, LOG_LOCAL4, LOG_LOCAL5, LOG_LOCAL6, LOG_LOCAL7,
		LOG_PID, LOG_CONS, LOG_NDELAY, LOG_ODELAY, LOG_NOWAIT, LOG_PERROR,
	};
	_Static_assert(sizeof native / sizeof *native == 34, "match the Wove array extent");
	// Compare each native value without assuming a common encoding across platforms.
	for (size_t i = 0; i < sizeof native / sizeof *native; ++i) {
		if (values[i] != native[i])
			return (int32_t)i + 1;
	}
	return 0;
}
