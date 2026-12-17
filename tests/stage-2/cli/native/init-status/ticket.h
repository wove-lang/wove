// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Use zero as the valid ticket and a negative result for a failed request.
static inline int claim(int available) { return available ? 0 : -1; }

// Verify an observer can use the original ticket in a later position.
static inline int read_ticket(int value, int ticket) { return ticket == 0 ? value : -1; }

// Report a deterministic release failure until the caller supplies permission.
static inline int surrender(int ticket, int permit) { return ticket == 0 && permit ? 0 : 17; }
