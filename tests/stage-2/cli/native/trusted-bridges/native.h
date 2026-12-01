/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#pragma once

/* Native int parameters/results deliberately differ from the declared Wove widths. */
static inline int native_convert(int value) { return value; }

/* The real declaration requires two operands so Clang diagnoses an actual bad call. */
static inline int native_pair(int left, int right) { return left + right; }

#define NATIVE_VARIADIC(first, ...) ((first) + (__VA_ARGS__))
#define NATIVE_OBJECT 42
