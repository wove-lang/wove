/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#include "observe.h"
#include <stdlib.h>

/* Limit the allocation fault to the pool and arm it at the selected submission. */
#define malloc object_fixture_malloc
#include "../../../../../vendor/wove-lib/worker/pool/wove_pool.h"
#undef malloc

/* Select the coordinator's allocation before passing the original submission through. */
static inline bool observed_submit(WoveCompletions *group, WovePool *permit,
		int32_t (*run)(int32_t), int32_t input, uint32_t key) {
	object_observer_submit();
	return wove_completions_submit(group, permit, run, input, key);
}

/* Release the slow child only after the coordinator receives a real result. */
static inline int32_t observed_join(WoveReceipt *receipt) {
	return object_observer_delivery(wove_receipt_join(receipt));
}

#define wove_completions_submit observed_submit
#define wove_receipt_join observed_join
