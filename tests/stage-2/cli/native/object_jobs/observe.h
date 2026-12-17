/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#ifndef WOVE_OBJECT_JOB_OBSERVE_H
#define WOVE_OBJECT_JOB_OBSERVE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
void object_observer_begin(bool inject);
bool object_observer_finish(void);
void *object_fixture_malloc(size_t size);
void object_observer_submit(void);
int32_t object_observer_delivery(int32_t status);
#endif
