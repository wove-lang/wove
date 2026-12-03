/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "resource.h"

/* All translation units audit the same original resource identities and drops. */
fixture_resource *fixture_resources[128];
uint32_t fixture_drop_counts[128];
uint32_t fixture_created, fixture_dropped;
