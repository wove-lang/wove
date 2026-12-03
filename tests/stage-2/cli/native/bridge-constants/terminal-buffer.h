// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <termios.h>
struct control_bytes { cc_t bytes[NCCS]; };
// Observe the true native extent and the last control character stored by Wove.
static inline int fixture_verify(const struct control_bytes *value) { return sizeof value->bytes / sizeof value->bytes[0] == NCCS && value->bytes[NCCS - 1] == (cc_t)42 ? 42 : 1; }
