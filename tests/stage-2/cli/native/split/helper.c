/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <required.h>
#include <foreign.h>
volatile int foreign_storage = WOVE_REQUIRED_MACRO;
/* Caller-owned C still receives the configured macro, include and codegen flags. */
int foreign_answer(void) {
	return foreign_storage + (WOVE_REQUIRED_VALUE - WOVE_REQUIRED_MACRO);
}
