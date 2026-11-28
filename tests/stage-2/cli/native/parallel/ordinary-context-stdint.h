// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// The generated declarations only need one integer type. Runtime support
// includes the complete system header through its own headers.
#if __INCLUDE_LEVEL__ > 2
#include_next <stdint.h>
#else
typedef int int32_t;

#if defined(FIXTURE_LATE_CONTEXT)
#undef FIXTURE_MAJOR
#define FIXTURE_MAJOR __LINE__
#elif defined(FIXTURE_LATE_NAME)
#define fixture_ordinary_score(value) ((value) + (__LINE__ << 1) + FIXTURE_EXTRA)
#endif

#endif
