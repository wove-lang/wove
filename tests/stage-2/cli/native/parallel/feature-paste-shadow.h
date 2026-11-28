// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#define FIXTURE_SHADOW(FIXTURE_SHADOW_) FIXTURE_SHADOW_ ## FIXTURE_SHADOW_
#define FIXTURE_SHADOW_X 1
enum { XX = 8, FIXTURE_SHADOW_RESULT = FIXTURE_SHADOW(X) };
