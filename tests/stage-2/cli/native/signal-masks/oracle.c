/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "oracle.h"
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stddef.h>

static sigset_t original_mask, expected_mask, expected_previous, worker_mask;
static struct sigaction original_action;
static volatile sig_atomic_t deliveries;
static int initialized, expected_result, expected_errno, expect_previous;
static pthread_t worker;
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t condition = PTHREAD_COND_INITIALIZER;
static int worker_active, worker_release, worker_result;

/* Compare membership, including invalid-number results, without comparing padding. */
static int same_set(const sigset_t *left, const sigset_t *right) {
	const int saved_errno = errno;
	int equal = 1;
	/* Native storage bounds the representable signal numbers on both target libcs. */
	for (size_t signal = 1; signal <= sizeof(sigset_t) * CHAR_BIT; ++signal) {
		/* Query both native sets; reserved or invalid signals must agree as well. */
		if (sigismember(left, (int)signal) != sigismember(right, (int)signal)) {
			equal = 0;
		}
	}
	errno = saved_errno;
	return equal;
}

/* Only async-signal-safe scalar state belongs in the fixture handler. */
static void received(int signal) {
	(void)signal;
	deliveries = 1;
}

/* Save native process state before installing a controlled, initially unblocked signal. */
int fixture_begin(void) {
	sigset_t mask, pending;
	struct sigaction action = {0};
	/* Refuse to consume any preexisting controlled pending signal. */
	if (pthread_sigmask(SIG_SETMASK, NULL, &original_mask) != 0 ||
		sigpending(&pending) != 0 || sigismember(&pending, SIGUSR1) != 0 ||
		sigismember(&pending, SIGUSR2) != 0 ||
		sigaction(SIGUSR1, NULL, &original_action) != 0) {
		return 1;
	}
	action.sa_handler = received;
	/* A successful install is tracked before any later operation can fail. */
	if (sigemptyset(&action.sa_mask) != 0 || sigaction(SIGUSR1, &action, NULL) != 0) {
		return 2;
	}
	initialized = 1;
	mask = original_mask;
	/* Every fixture exit restores the saved mask and action through fixture_finish. */
	if (sigdelset(&mask, SIGUSR1) != 0 || sigdelset(&mask, SIGUSR2) != 0 ||
		pthread_sigmask(SIG_SETMASK, &mask, NULL) != 0) {
		return 3;
	}
	return 0;
}

/* Capture a direct native operation and reset precisely the same starting state. */
int fixture_prepare(int threaded, int how, const sigset_t *set, int previous) {
	sigset_t before;
	/* All process-mask operations finish before a worker is created. */
	if (worker_active || pthread_sigmask(SIG_SETMASK, NULL, &before) != 0) {
		return 1;
	}
	expect_previous = previous;
	errno = E2BIG;
	expected_result = threaded ? pthread_sigmask(how, set, previous ? &expected_previous : NULL)
		: sigprocmask(how, set, previous ? &expected_previous : NULL);
	expected_errno = errno;
	/* Copy native results into C-owned records, without retaining a Wove loan. */
	if (pthread_sigmask(SIG_SETMASK, NULL, &expected_mask) != 0 ||
		pthread_sigmask(SIG_SETMASK, &before, NULL) != 0) {
		return 2;
	}
	errno = E2BIG;
	return 0;
}

/* Compare raw status, errno, independent previous storage and the effective native mask. */
int fixture_match(int result, int observed_errno, const sigset_t *previous) {
	sigset_t actual;
	/* Failure output storage is unspecified and must never be inspected. */
	if (result != expected_result || observed_errno != expected_errno ||
		pthread_sigmask(SIG_SETMASK, NULL, &actual) != 0 || !same_set(&actual, &expected_mask)) {
		return 1;
	}
	/* A successful query with previous storage must preserve the complete logical set. */
	if (result == 0 && expect_previous && (previous == NULL || !same_set(previous, &expected_previous))) {
		return 2;
	}
	return 0;
}

/* Compare the complete logical pending set with a fresh native query, preserving errno. */
int fixture_pending(const sigset_t *observed) {
	sigset_t expected;
	const int saved_errno = errno;
	const int result = sigpending(&expected);
	const int equal = result == 0 && same_set(observed, &expected);
	errno = saved_errno;
	return equal ? 0 : 1;
}

/* Read errno immediately after the public Wove call, before another native operation. */
int fixture_errno(void) {
	return errno;
}

/* Observe whether the owned handler has received the controlled pending signal. */
int fixture_deliveries(void) {
	return (int)deliveries;
}

/* Wait until the main thread has changed its own mask, then query the inherited mask. */
static void *observe_worker(void *unused) {
	sigset_t actual;
	(void)unused;
	(void)pthread_mutex_lock(&mutex);
	/* The condition handshake avoids timing assumptions and busy waits. */
	while (!worker_release) {
		(void)pthread_cond_wait(&condition, &mutex);
	}
	(void)pthread_mutex_unlock(&mutex);
	worker_result = pthread_sigmask(SIG_SETMASK, NULL, &actual);
	/* A change in the main thread must not change this thread's inherited mask. */
	if (worker_result == 0 && !same_set(&actual, &worker_mask)) {
		worker_result = 1;
	}
	return NULL;
}

/* Keep all thread handles and synchronization native; Wove borrows no retained state. */
int fixture_worker_start(void) {
	/* Save the mask that the new worker must inherit. */
	if (worker_active || pthread_sigmask(SIG_SETMASK, NULL, &worker_mask) != 0) {
		return 1;
	}
	worker_release = 0;
	worker_result = 0;
	/* Record only a successfully created worker for the shared cleanup epilogue. */
	if (pthread_create(&worker, NULL, observe_worker, NULL) != 0) {
		return 2;
	}
	worker_active = 1;
	return 0;
}

/* Release and join the owned worker on both normal and early paths. */
int fixture_worker_finish(void) {
	/* An early return before thread creation owns no join obligation. */
	if (!worker_active) {
		return 0;
	}
	(void)pthread_mutex_lock(&mutex);
	worker_release = 1;
	(void)pthread_cond_signal(&condition);
	(void)pthread_mutex_unlock(&mutex);
	/* A successful join makes the worker's result safe to inspect. */
	if (pthread_join(worker, NULL) != 0) {
		return 1;
	}
	worker_active = 0;
	return worker_result;
}

/* Drain only our controlled signal while its handler is live, then restore native state. */
int fixture_finish(void) {
	int result = fixture_worker_finish();
	sigset_t mask, pending, restored;
	/* Partial setup failures still reach this shared cleanup. */
	if (initialized) {
		mask = original_mask;
		/* Releasing our pending signal must happen before restoring the original action. */
		if (sigdelset(&mask, SIGUSR1) != 0 || pthread_sigmask(SIG_SETMASK, &mask, NULL) != 0 ||
			sigpending(&pending) != 0 || sigismember(&pending, SIGUSR1) != 0) {
			result = 2;
		}
		/* Attempt both restoration operations even if the first one fails. */
		if (sigaction(SIGUSR1, &original_action, NULL) != 0) {
			result = 3;
		}
		/* Compare logical membership after restoring every original mask bit. */
		if (pthread_sigmask(SIG_SETMASK, &original_mask, NULL) != 0 ||
			pthread_sigmask(SIG_SETMASK, NULL, &restored) != 0 || !same_set(&restored, &original_mask)) {
			result = 4;
		}
		initialized = 0;
	}
	return result;
}
