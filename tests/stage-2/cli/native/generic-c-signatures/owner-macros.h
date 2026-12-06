/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_GENERIC_NATIVE_OWNER_MACROS_H
#define WOVE_GENERIC_NATIVE_OWNER_MACROS_H
#include "./owners-base.h"
/* Read only the original allocation; the private registry belongs to the calling unit. */
#define native_owner_read(handle) ((handle)->value)
#endif
