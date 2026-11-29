/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef struct fixture_owner { char bytes[3]; } *fixture_owner;
static inline fixture_owner fixture_new(void) {
	fixture_owner value = malloc(sizeof *value);
	if (value != NULL) { value->bytes[0] = 3; value->bytes[1] = 2; value->bytes[2] = 0; }
	return value;
}
static inline int32_t fixture_drop(fixture_owner value) {
	if (value != NULL) { memset(value, 0, sizeof *value); free(value); }
	return 0;
}
static inline const char *fixture_owned_bytes(fixture_owner value) { return value->bytes; }
static inline const char *fixture_owned_effect(fixture_owner value, int32_t status) { (void)status; return value->bytes; }
