// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdint.h>

int32_t observe_cancel(void (*run)(void));
void cancel_producer(uint32_t cookie, uint32_t index);
