/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#include <stdint.h>
#include <stdlib.h>
#include "wove_runtime.h"

WVRT_DECLARE_RECORD_WORKERS()

/* Exercise the runtime's non-POSIX branch without claiming an execution on another target. */
int main(void) {
	if (wvrt_worker_pool_open(1, 1) != NULL) { abort(); }
	if (wvrt_worker_pool_open_lazy(UINT32_MAX, UINT32_MAX) != NULL) { abort(); }
	if (wvrt_worker_pool_reserve(NULL) != NULL) { abort(); }
	if (wvrt_worker_pool_reserve_wait(NULL) != NULL) { abort(); }
	if (wvrt_worker_pool_close(NULL)) { abort(); }
	wvrt_worker_pool_drop(NULL);
	wvrt_worker_permit_drop(NULL);
	wvrt_array *pending = wvrt_worker_queue_at_span(0, 17, 47);
	if (wvrt_worker_queue_has_ready_at_span(NULL, pending, 0, 17, 47)) { abort(); }
	if (wvrt_worker_queue_wait_ready_index_at_span(NULL, pending, 0, 17, 47) != -1) { abort(); }
	wvrt_array *unsubmitted = wvrt_array_new_u8_at_span(1, 0, 17, 47);
	if (wvrt_worker_try_spawn_on_at_span(pending, NULL, NULL, NULL, unsubmitted, 0, 0, 0, 17, 47)) { abort(); }
	if (pending->wvrt_length != 0 || unsubmitted->wvrt_length != 1) { abort(); }
	wvrt_array_drop(unsubmitted);
	wvrt_worker_queue_drop(pending);
	wvrt_array *jobs = wvrt_array_new_at_span(0, sizeof(wvrt_array *), _Alignof(wvrt_array *), 0, 0, 0);
	wvrt_worker_map_layout rows = WVRT_WORKER_MAP_ARRAY_LAYOUT;
	wvrt_array *result = wvrt_worker_map_on_at_span(NULL, NULL, NULL, jobs, rows, rows, 0, 17, 47);
	if (result->wvrt_length != 0) { abort(); }
	wvrt_array_drop(result);
	return 0;
}
