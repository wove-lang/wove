// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <unistd.h>
// Require both actual native output calls without enabling features.
static inline void ids_available(void) { (void)&getresuid;(void)&getresgid; }
