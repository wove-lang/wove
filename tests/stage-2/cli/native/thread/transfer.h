/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#ifndef WOVE_TEST_TRANSFER_H
#define WOVE_TEST_TRANSFER_H

#include "wove_runtime.h"
#include <stdlib.h>

static wvrt_exchange retained;

/* Retain a value beyond this call and invoke the operation bound by its producer. */
static inline bool capture_frame(wvrt_exchange_adapter run, void *peer) {
	if (!run(&retained, peer, WVRT_EXCHANGE_PREPARE)) return false;
	if (!run(&retained, peer, WVRT_EXCHANGE_SWAP)) abort();
	if (!retained.adapter(&retained, NULL, WVRT_EXCHANGE_INVOKE)) abort();
	return true;
}

/* A mismatched collector leaves the original nominal value available for retry. */
static inline bool recover_frame(wvrt_exchange_adapter run, void *peer) {
	if (!run(&retained, peer, WVRT_EXCHANGE_SWAP)) return false;
	if (!retained.adapter(&retained, NULL, WVRT_EXCHANGE_DROP)) abort();
	return true;
}

#endif
