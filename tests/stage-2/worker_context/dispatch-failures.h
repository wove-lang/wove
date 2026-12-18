// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

void arm_fault(uint8_t kind);
bool refused(void);
bool on_service(void);
int32_t balance(void);
void *tracked_malloc(size_t size);
void *tracked_calloc(size_t count, size_t width);
void tracked_free(void *pointer);
int tracked_lock(pthread_mutex_t *mutex);
int tracked_unlock(pthread_mutex_t *mutex);
int tracked_start(pthread_t *, const pthread_attr_t *, void *(*)(void *), void *);

#define malloc tracked_malloc
#define calloc tracked_calloc
#define free tracked_free
#define pthread_create tracked_start
#define pthread_mutex_lock tracked_lock
#define pthread_mutex_unlock tracked_unlock
