/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#ifndef WOVE_POOL_OBSERVE_H
#define WOVE_POOL_OBSERVE_H

#include <pthread.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>

int32_t starts(void);
int32_t joins(void);
void fail_start_after(int32_t count);
void fail_allocation(void);
void *observed_allocate(size_t size);
int observed_start(pthread_t *, const pthread_attr_t *, void *(*)(void *), void *);
int observed_join(pthread_t, void **);
int32_t gated(int32_t value);
void begin_gate(void);
void release_gate(void);

#define malloc observed_allocate
#define pthread_create observed_start
#define pthread_join observed_join

#endif
