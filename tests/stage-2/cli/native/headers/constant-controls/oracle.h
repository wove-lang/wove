// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdint.h>
#include "./user.h"

#ifdef CONTROL_BUILD
#error invalid_native_constant_control
#endif

#ifdef TEST_MEMBER
// Keep the selected native expression separate from the imported Wove value.
static inline int32_t fixture_value(void)
{
#if defined(CONTROL_LINK)
	extern int missing_constant_control(void);
	return missing_constant_control();
#elif defined(CONTROL_NONCONSTANT)
	extern volatile int changing_constant_control;
	return changing_constant_control;
#elif defined(CONTROL_WRONG)
	return TEST_MEMBER + 1;
#else
	return TEST_MEMBER;
#endif
}
#endif

#ifdef CONTROL_NONCONSTANT
volatile int changing_constant_control = 3;
#endif
