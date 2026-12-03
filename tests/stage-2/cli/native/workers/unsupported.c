/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#include <stdint.h>
#include <stdlib.h>
#include "wove_runtime.h"

/* Exercise the runtime's non-POSIX branch without claiming an execution on another target. */
int main(void) {
	if (wvrt_worker_pool_open(1, 1) != NULL) { abort(); }
	if (wvrt_worker_pool_open_lazy(UINT32_MAX, UINT32_MAX) != NULL) { abort(); }
	if (wvrt_worker_pool_reserve(NULL) != NULL) { abort(); }
	if (wvrt_worker_pool_reserve_wait(NULL) != NULL) { abort(); }
	if (wvrt_worker_pool_close(NULL)) { abort(); }
	wvrt_worker_pool_drop(NULL);
	wvrt_worker_permit_drop(NULL);
	wvrt_array *jobs = wvrt_array_new_at_span(0, sizeof(wvrt_array *), _Alignof(wvrt_array *), 0, 0, 0);
	wvrt_worker_map_layout rows = WVRT_WORKER_MAP_ARRAY_LAYOUT;
	wvrt_array *result = wvrt_worker_map_on_at_span(NULL, NULL, NULL, jobs, rows, rows, 0, 17, 47);
	if (result->wvrt_length != 0) { abort(); }
	wvrt_array_drop(result);
	return 0;
}
