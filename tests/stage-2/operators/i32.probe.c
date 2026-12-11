// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <inttypes.h>
#include <stdio.h>

#undef main

int wove_emitted_main(int argc, char **argv);
int32_t wgfhOEnJclTMzyOElld_add(int32_t, int32_t);
int32_t wgfhOEnJclTMzyOElld_subtract(int32_t, int32_t);
_Bool wgfhOEnJclTMzyOElld_less(int32_t, int32_t);
_Bool wgfhOEnJclTMzyOElld_equal(int32_t, int32_t);
_Bool wgfhOEnJclTMzyOElld_comparison_argument(void);
_Bool wgfhOEnJclTMzyOElld_truth(void);
_Bool wgfhOEnJclTMzyOElld_falsity(void);

// Report the cursor result, dynamic wrap boundaries, and the boolean helpers' values.
int main(int argc, char **argv) {
	return printf("%d %" PRId32 " %" PRId32 " %" PRId32 " %" PRId32 " %d %d %d %d %d %d %d\n",
		wove_emitted_main(argc, argv),
		wgfhOEnJclTMzyOElld_add(INT32_MAX, 1), wgfhOEnJclTMzyOElld_add(INT32_MIN, -1),
		wgfhOEnJclTMzyOElld_subtract(INT32_MIN, 1), wgfhOEnJclTMzyOElld_subtract(INT32_MAX, -1),
		wgfhOEnJclTMzyOElld_less(-1, 0), wgfhOEnJclTMzyOElld_less(0, -1),
		wgfhOEnJclTMzyOElld_equal(-1, -1), wgfhOEnJclTMzyOElld_equal(-1, 0),
		wgfhOEnJclTMzyOElld_comparison_argument(), wgfhOEnJclTMzyOElld_truth(), wgfhOEnJclTMzyOElld_falsity()) < 0;
}
