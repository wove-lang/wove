/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#include <stdint.h>
#include <stdlib.h>
#include <limits.h>

static char fixture_macro_values[] = {3, CHAR_MAX, 0};
static char fixture_literal_1[] = {4, 0};
static int32_t fixture_macro_calls;
struct fixture_macro_row { int32_t tag; char bytes[3]; };
#define fixture_macro(value) ((value) ? (fixture_macro_calls++, fixture_macro_values) : (char *)0)
#define fixture_macro_literal(value) fixture_literal_##value
#define fixture_macro_tokens(type, member) ((void)sizeof(((type *)0)->member), fixture_macro_values)
#define fixture_macro_owner(value) ((value)->bytes)
#define fixture_macro_choice(value) __builtin_choose_expr((value) == 1, fixture_macro_values, (int *)0)

/* Supply an owner whose byte member requires the real typed macro operand. */
static inline struct fixture_macro_row *fixture_macro_new(void) {
	struct fixture_macro_row *value = malloc(sizeof *value);
	if (value != NULL) { value->bytes[0] = 5; value->bytes[1] = 2; value->bytes[2] = 0; }
	return value;
}
/* Release the source only after Wove has made its independent copy. */
static inline int32_t fixture_macro_drop(struct fixture_macro_row *value) {
	free(value);
	return 0;
}
/* Count runtime expansions without including unevaluated compile-time checks. */
static inline int32_t fixture_macro_count(void) { return fixture_macro_calls; }
/* Mutate the original storage after all snapshots have completed. */
static inline void fixture_macro_mutate(void) { fixture_macro_values[0] = 99; }

/* Mix an ordinary function result into the same validation batch as macro calls. */
static inline char *fixture_macro_function(int32_t value) { return value ? fixture_macro_values : NULL; }
