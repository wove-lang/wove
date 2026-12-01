// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <sys/msg.h>
#include <stdint.h>
#include <stddef.h>

// Inspect the actual queue identifier returned through the Wove bridge.
static inline _Bool fixture_inspect(int identifier) {
    struct msqid_ds record;
    return msgctl(identifier, IPC_STAT, &record) == 0;
}
// Remove the fixture queue even when a later assertion fails.
static inline int fixture_remove(int identifier) { return msgctl(identifier, IPC_RMID, NULL); }

#ifdef TEST_MEMBER
// Read one selected native macro for the grouped Wove comparison.
static inline int fixture_integer(void) { return (int)TEST_MEMBER; }
#endif

#ifdef TEST_MEMBER
// Read one selected native macro for the grouped Wove comparison.
static inline key_t fixture_key(void) { return (key_t)TEST_MEMBER; }
#endif
