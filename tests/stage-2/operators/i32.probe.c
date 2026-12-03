// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <inttypes.h>
#include <stdio.h>

#undef main

int wove_emitted_main(int argc, char **argv);
int32_t wgf_hOEnJclTMzyOElld_add(int32_t, int32_t);
int32_t wgf_hOEnJclTMzyOElld_subtract(int32_t, int32_t);
_Bool wgf_hOEnJclTMzyOElld_less(int32_t, int32_t);
_Bool wgf_hOEnJclTMzyOElld_equal(int32_t, int32_t);
_Bool wgf_hOEnJclTMzyOElld_comparison_argument(void);
_Bool wgf_hOEnJclTMzyOElld_truth(void);
_Bool wgf_hOEnJclTMzyOElld_falsity(void);

// Report the cursor result, dynamic wrap boundaries, and the boolean helpers' values.
int main(int argc, char **argv) {
	return printf("%d %" PRId32 " %" PRId32 " %" PRId32 " %" PRId32 " %d %d %d %d %d %d %d\n",
		wove_emitted_main(argc, argv),
		wgf_hOEnJclTMzyOElld_add(INT32_MAX, 1), wgf_hOEnJclTMzyOElld_add(INT32_MIN, -1),
		wgf_hOEnJclTMzyOElld_subtract(INT32_MIN, 1), wgf_hOEnJclTMzyOElld_subtract(INT32_MAX, -1),
		wgf_hOEnJclTMzyOElld_less(-1, 0), wgf_hOEnJclTMzyOElld_less(0, -1),
		wgf_hOEnJclTMzyOElld_equal(-1, -1), wgf_hOEnJclTMzyOElld_equal(-1, 0),
		wgf_hOEnJclTMzyOElld_comparison_argument(), wgf_hOEnJclTMzyOElld_truth(), wgf_hOEnJclTMzyOElld_falsity()) < 0;
}
