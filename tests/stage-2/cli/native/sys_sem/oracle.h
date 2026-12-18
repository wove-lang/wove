// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <sys/sem.h>
#include <stdint.h>

#ifdef TEST_MEMBER
// Read one selected native macro for the grouped Wove comparison.
static inline int fixture_integer(void) { return (int)TEST_MEMBER; }
#endif

#ifdef TEST_MEMBER
// Read one selected native macro for the grouped Wove comparison.
static inline key_t fixture_key(void) { return (key_t)TEST_MEMBER; }
#endif

// Inspect only the caller's record without creating or changing any semaphore set.
static inline int check_status(const struct semid_ds *status) {
	return status->sem_perm.mode == 0600 && status->sem_nsems == 3 &&
		status->sem_otime == 5 && status->sem_ctime == 7 ? 42 : 2;
}
