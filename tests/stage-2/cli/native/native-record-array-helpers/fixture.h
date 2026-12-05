/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_NATIVE_RECORD_ARRAY_HELPERS_H
#define WOVE_NATIVE_RECORD_ARRAY_HELPERS_H
#include <errno.h>
#include <stdint.h>
#include <sys/time.h>
struct wove_helper_pair { int x; int y; uintptr_t slot; };
static inline int helper_pairs_fill(struct wove_helper_pair *values) {
	values[0].x = 10; values[0].y = 11; values[0].slot = (uintptr_t)&values[0];
	values[1].x = 9; values[1].y = 12; values[1].slot = (uintptr_t)&values[1];
	errno = EAGAIN;
	return 17;
}
static inline int helper_pairs_check(const struct wove_helper_pair *values) {
	if (values[0].slot != (uintptr_t)&values[0] || values[1].slot != (uintptr_t)&values[1] ||
		values[0].x != 10 || values[0].y != 11 || values[1].x != 9 || values[1].y != 12) {
		errno = EINVAL; return -1;
	}
	errno = EBUSY;
	return values[0].x + values[0].y + values[1].x + values[1].y;
}
static inline int helper_times_fill(struct timeval *values) {
	values[0].tv_sec = 1700000000; values[0].tv_usec = 123456;
	values[1].tv_sec = 1700000100; values[1].tv_usec = 789012;
	errno = EAGAIN;
	return 23;
}
static inline int helper_times_check(const struct timeval *values) {
	if (values[0].tv_sec != 1700000000 || values[0].tv_usec != 123456 ||
		values[1].tv_sec != 1700000100 || values[1].tv_usec != 789012) {
		errno = EINVAL; return -1;
	}
	errno = EBUSY;
	return 42;
}
static inline int helper_times_missing(const struct timeval *values) {
	return utimes("wove-native-array-view/missing-parent/input", values);
}
static inline int helper_errno(void) { return errno; }
#endif
