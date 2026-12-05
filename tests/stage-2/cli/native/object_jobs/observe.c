/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#include "wove_runtime.h"
WVRT_DECLARE_RECORD_WORKERS()
#include <fcntl.h>
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>

static pthread_t coordinator;
static unsigned delivered, submissions;
static bool inject_submission, rejected;
static _Thread_local bool reject_frame;

/* The fixture begins observation before its unrelated child and owned object batch. */
void object_observer_begin(bool inject) {
	coordinator = pthread_self();
	inject_submission = inject;
}

/* Arm one fixture-owned frame fault at the real pooled submission entry. */
void __cyg_profile_func_enter(void *function, void *caller) {
	(void)caller;
	/* Only the second coordinator submission may lose its already-launched PID frame. */
	if (function == (void *)wvrt_worker_try_spawn_on_at_span) {
		if (!pthread_equal(coordinator, pthread_self())) { abort(); }
		if (inject_submission && submissions == 1) { reject_frame = true; }
		++submissions;
	}
}

/* Publish delivery at the real coordinator-side receipt return, never at OS PID disappearance. */
void __cyg_profile_func_exit(void *function, void *caller) {
	(void)caller;
	/* Only the ordinary runtime join return is a collector observation boundary. */
	if (function != (void *)wvrt_worker_join_at_span) { return; }
	if (!pthread_equal(coordinator, pthread_self())) { abort(); }
	++delivered;
	/* The slow child needs the first actual delivery; it cannot unblock from worker-side reaping. */
	if (delivered == 1) {
		int descriptor = open("delivered", O_WRONLY | O_CREAT | O_EXCL, 0600);
		if (descriptor < 0 || close(descriptor) != 0) { abort(); }
	}
}

/* Restrict the fault to the coordinator's next frame allocation, excluding concurrent result packing. */
void *object_fixture_malloc(size_t size) {
	if (reject_frame) { reject_frame = false; rejected = true; return NULL; }
	return malloc(size);
}

/* A fault case must prove that its selected allocation actually failed and was consumed once. */
bool object_observer_finish(void) {
	return !reject_frame && (rejected == inject_submission);
}
