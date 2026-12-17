// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdint.h>

// Both loans refer to the same live descriptor for the whole invocation.
static inline int32_t twice(const void *ctx, int32_t (*run)(const void *, const void *)) {
	return run(ctx, ctx);
}
