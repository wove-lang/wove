/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <stdint.h>

struct fixture_status { int32_t value; };
#define FIXTURE_NO_STATUS (-1)

/* Invoke the real borrowed callback through its checked record and string ABI. */
static inline int32_t fixture_invoke(int32_t (*callback)(const char *, const struct fixture_status *, int32_t)) {
	const struct fixture_status status = {42};
	return callback("abc", &status, 0);
}
