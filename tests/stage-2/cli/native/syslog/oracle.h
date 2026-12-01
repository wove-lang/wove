// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <syslog.h>

// Compute the platform's priority mask independently of Wove's macro argument path.
static inline int fixture_mask(void) { return LOG_MASK(LOG_ERR); }
// Compute the platform's inclusive mask independently of Wove's macro argument path.
static inline int fixture_upto(void) { return LOG_UPTO(LOG_ERR); }
