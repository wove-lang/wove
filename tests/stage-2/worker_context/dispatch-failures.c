// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#undef malloc
#undef calloc
#undef free
#undef pthread_create
#undef pthread_mutex_lock
#undef pthread_mutex_unlock
#include <stdatomic.h>

typedef enum { Idle, Window, Service, Start, Rejected } Fault;
static _Thread_local Fault fault;
static _Thread_local unsigned depth;
static atomic_int allocations;
static pthread_t coordinator;

// Select a coordinator-only fault after the pool and inputs have been prepared.
void arm_fault(uint8_t kind) {
	coordinator = pthread_self();
	switch (kind) {
	case 'w': fault = Window; break;
	case 's': fault = Service; break;
	case 't': fault = Start; break;
	default: abort();
	}
}

// Require exactly one observed refusal before accepting a retry.
bool refused(void) { return fault == Rejected; }

// A successful callback must run on a service thread.
bool on_service(void) { return !pthread_equal(coordinator, pthread_self()); }

// Compare live storage before construction and after all pool owners leave scope.
int32_t balance(void) { return atomic_load(&allocations); }

// Distinguish frame storage during locked lazy service admission from batch setup.
int tracked_lock(pthread_mutex_t *mutex) {
	int status = pthread_mutex_lock(mutex);
	if (!status) ++depth;
	return status;
}

// Stop observing admission when the coordinator releases its lock.
int tracked_unlock(pthread_mutex_t *mutex) {
	int status = pthread_mutex_unlock(mutex);
	if (!status) --depth;
	return status;
}

// Refuse the selected descriptor before any service can read an item.
void *tracked_malloc(size_t size) {
	if (fault == Window || (fault == Service && depth)) {
		fault = Rejected;
		return NULL;
	}
	void *value = malloc(size);
	if (value) atomic_fetch_add(&allocations, 1);
	return value;
}

// Count successful backing allocations independently of descriptor failures.
void *tracked_calloc(size_t count, size_t width) {
	void *value = calloc(count, width);
	if (value) atomic_fetch_add(&allocations, 1);
	return value;
}

// Count releases from both coordinator and worker cleanup.
void tracked_free(void *value) {
	if (value) atomic_fetch_sub(&allocations, 1);
	free(value);
}

// Preserve actual pthread execution on the retry path.
int tracked_start(pthread_t *id, const pthread_attr_t *attr, void *(*run)(void *), void *data) {
	if (fault == Start) {
		fault = Rejected;
		return 1;
	}
	return pthread_create(id, attr, run, data);
}
