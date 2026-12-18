// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <sys/shm.h>
#include <stdint.h>
#include <stddef.h>

// Inspect the actual kernel object created by the Wove shmget call.
static inline _Bool fixture_inspect(int identifier, size_t size, int64_t boundary) {
    struct shmid_ds record;
    return boundary == (int64_t)SHMLBA && shmctl(identifier, IPC_STAT, &record) == 0 && record.shm_segsz >= size;
}
// Remove the fixture object on every path after successful creation.
static inline int fixture_remove(int identifier) { return shmctl(identifier, IPC_RMID, NULL); }

#ifdef TEST_MEMBER
// Read one selected native macro for the grouped Wove comparison.
static inline int fixture_integer(void) { return (int)TEST_MEMBER; }
#endif

#ifdef TEST_MEMBER
// Read one selected native macro for the grouped Wove comparison.
static inline key_t fixture_key(void) { return (key_t)TEST_MEMBER; }
#endif
