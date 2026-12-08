/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_STACK_SIZE_ORACLE_H
#define WOVE_STACK_SIZE_ORACLE_H
#include <stdbool.h>
#include <pthread.h>
/* Compare the native value without assuming a width, default size or stack address. */
static inline bool stack_size_matches(size_t value) {
 return value == pthread_get_stacksize_np(pthread_self());
}
#endif
