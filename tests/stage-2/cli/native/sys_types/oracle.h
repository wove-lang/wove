// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <sys/types.h>
#include <stdint.h>

// Return the native dev_t all-one value without assuming its bit width.
static inline dev_t fixture_Dev(void) { return (dev_t)-1; }
// Check the returned native dev_t value after its Wove round trip.
static inline _Bool check_Dev(dev_t value) { return value == (dev_t)-1; }

// Return the native gid_t all-one value without assuming its bit width.
static inline gid_t fixture_Gid(void) { return (gid_t)-1; }
// Check the returned native gid_t value after its Wove round trip.
static inline _Bool check_Gid(gid_t value) { return value == (gid_t)-1; }

// Return the native ino_t all-one value without assuming its bit width.
static inline ino_t fixture_Ino(void) { return (ino_t)-1; }
// Check the returned native ino_t value after its Wove round trip.
static inline _Bool check_Ino(ino_t value) { return value == (ino_t)-1; }

// Return the native mode_t all-one value without assuming its bit width.
static inline mode_t fixture_Mode(void) { return (mode_t)-1; }
// Check the returned native mode_t value after its Wove round trip.
static inline _Bool check_Mode(mode_t value) { return value == (mode_t)-1; }

// Return the native nlink_t all-one value without assuming its bit width.
static inline nlink_t fixture_Nlink(void) { return (nlink_t)-1; }
// Check the returned native nlink_t value after its Wove round trip.
static inline _Bool check_Nlink(nlink_t value) { return value == (nlink_t)-1; }

// Return the native off_t all-one value without assuming its bit width.
static inline off_t fixture_Offset(void) { return (off_t)-1; }
// Check the returned native off_t value after its Wove round trip.
static inline _Bool check_Offset(off_t value) { return value == (off_t)-1; }

// Return the native pid_t all-one value without assuming its bit width.
static inline pid_t fixture_Pid(void) { return (pid_t)-1; }
// Check the returned native pid_t value after its Wove round trip.
static inline _Bool check_Pid(pid_t value) { return value == (pid_t)-1; }

// Return the native size_t all-one value without assuming its bit width.
static inline size_t fixture_Size(void) { return (size_t)-1; }
// Check the returned native size_t value after its Wove round trip.
static inline _Bool check_Size(size_t value) { return value == (size_t)-1; }

// Return the native ssize_t all-one value without assuming its bit width.
static inline ssize_t fixture_SSize(void) { return (ssize_t)-1; }
// Check the returned native ssize_t value after its Wove round trip.
static inline _Bool check_SSize(ssize_t value) { return value == (ssize_t)-1; }

// Return the native uid_t all-one value without assuming its bit width.
static inline uid_t fixture_Uid(void) { return (uid_t)-1; }
// Check the returned native uid_t value after its Wove round trip.
static inline _Bool check_Uid(uid_t value) { return value == (uid_t)-1; }
