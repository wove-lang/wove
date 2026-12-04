// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdint.h>

// The inner producer and outer verifier share one authored evaluation-order counter.
int32_t nested_calls;
