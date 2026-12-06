/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "oracle.h"
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stddef.h>

static const int numbers[] = {SIGUSR1, SIGUSR2};
static sigset_t original_mask, blocked_mask, expected_mask, expected_set;
static struct sigaction original_actions[2], expected_restored_actions[2];
static volatile sig_atomic_t received[2];
static int mask_changed, installed[2], owned_pending[2], restoration_known[2];
static int expected_result, expected_errno, expected_selected, expected_received[2];

/* Compare complete native membership results without relying on opaque padding. */
static int same_set(const sigset_t *left, const sigset_t *right) {
	const int saved_errno = errno;
	int equal = 1;
	/* Native storage bounds the representable signal numbers on both target libcs. */
	for (size_t signal = 1; signal <= sizeof(sigset_t) * CHAR_BIT; ++signal) {
		/* Invalid and reserved signal-number results must agree too. */
		if (sigismember(left, (int)signal) != sigismember(right, (int)signal)) {
			equal = 0;
		}
	}
	errno = saved_errno;
	return equal;
}

/* Touch only async-signal-safe scalar state in the controlled native handler. */
static void record_signal(int signal) {
	/* Each controlled signal must identify its own delivery. */
	if (signal == SIGUSR1) {
		received[0] = 1;
	} else if (signal == SIGUSR2) {
		received[1] = 1;
	}
}

/* Preserve incoming masks and dispositions before acquiring any fixture state. */
int fixture_begin(int partial) {
	sigset_t pending;
	struct sigaction action = {0};
	/* Refuse preexisting pending signals instead of consuming another owner's state. */
	if (pthread_sigmask(SIG_SETMASK, NULL, &original_mask) != 0 ||
		sigpending(&pending) != 0 || sigismember(&pending, SIGUSR1) != 0 ||
		sigismember(&pending, SIGUSR2) != 0) {
		return 1;
	}
	blocked_mask = original_mask;
	/* Blocking both signals makes every later queue/wait transition deterministic. */
	if (sigaddset(&blocked_mask, SIGUSR1) != 0 || sigaddset(&blocked_mask, SIGUSR2) != 0 ||
		pthread_sigmask(SIG_SETMASK, &blocked_mask, NULL) != 0) {
		return 2;
	}
	mask_changed = 1;
	action.sa_handler = record_signal;
	/* Initialization must finish before either disposition is replaced. */
	if (sigemptyset(&action.sa_mask) != 0) {
		return 3;
	}
	/* Track each successful install independently for partial-initialization cleanup. */
	for (int index = 0; index < 2; ++index) {
		/* Save the native action atomically with installing our own. */
		if (sigaction(numbers[index], &action, &original_actions[index]) != 0) {
			return 4;
		}
		installed[index] = 1;
		/* Native restoration may normalize private flags; observe its result directly. */
		if (sigaction(numbers[index], &original_actions[index], NULL) != 0 ||
			sigaction(numbers[index], NULL, &expected_restored_actions[index]) != 0) {
			return 5;
		}
		restoration_known[index] = 1;
		/* Reinstall the controlled handler only after its restoration control is known. */
		if (sigaction(numbers[index], &action, NULL) != 0) {
			return 6;
		}
		/* An early caller exit exercises cleanup after the first successful install. */
		if (partial) {
			return 0;
		}
	}
	return 0;
}

/* Queue one thread-directed owned signal while it is blocked in this thread. */
static int queue_signal(int which) {
	sigset_t pending;
	owned_pending[which] = 1;
	/* Successful raise must leave the selected signal pending before Wove can wait. */
	if (raise(numbers[which]) != 0 || sigpending(&pending) != 0 ||
		sigismember(&pending, numbers[which]) != 1) {
		return 1;
	}
	return 0;
}

/* Compare with a real C call, then recreate the same pending signal and input. */
int fixture_prepare(int operation, int which, sigset_t *set) {
	sigset_t current, pending;
	/* The fixture never waits on invalid masks, unsupported operations or stale state. */
	if (operation < 0 || operation > 1 || which < 0 || which > 1 ||
		pthread_sigmask(SIG_SETMASK, NULL, &current) != 0 || !same_set(&current, &blocked_mask) ||
		sigpending(&pending) != 0 || sigismember(&pending, SIGUSR1) != 0 ||
		sigismember(&pending, SIGUSR2) != 0) {
		return 1;
	}
	/* Wait accepts from a singleton; suspension temporarily unblocks only that signal. */
	if (operation == 0) {
		/* Build a fully initialized native set in the caller's storage. */
		if (sigemptyset(set) != 0 || sigaddset(set, numbers[which]) != 0) {
			return 2;
		}
	} else {
		*set = blocked_mask;
		/* Retain every unrelated bit of the saved mask. */
		if (sigdelset(set, numbers[which]) != 0) {
			return 3;
		}
	}
	expected_set = *set;
	received[0] = received[1] = 0;
	expected_selected = -17;
	/* A pending signal removes timing and worker scheduling from the native reference. */
	if (queue_signal(which) != 0) {
		return 4;
	}
	errno = E2BIG;
	expected_result = operation == 0 ? sigwait(set, &expected_selected) : sigsuspend(set);
	expected_errno = errno;
	/* Confirm that the reference exercised the intended accept-versus-handler contract. */
	if ((operation == 0 && (expected_result != 0 || expected_selected != numbers[which] ||
		received[0] != 0 || received[1] != 0)) ||
		(operation == 1 && (expected_result != -1 || expected_errno != EINTR ||
		received[which] != 1 || received[1 - which] != 0)) ||
		pthread_sigmask(SIG_SETMASK, NULL, &expected_mask) != 0 ||
		!same_set(&expected_mask, &blocked_mask) || !same_set(set, &expected_set) ||
		sigpending(&pending) != 0 || sigismember(&pending, numbers[which]) != 0) {
		return 5;
	}
	owned_pending[which] = 0;
	expected_received[0] = (int)received[0];
	expected_received[1] = (int)received[1];
	received[0] = received[1] = 0;
	/* Recreate exactly the state used by the direct native reference. */
	if (queue_signal(which) != 0) {
		return 6;
	}
	errno = E2BIG;
	return 0;
}

/* Preserve the immediate errno observation across the Wove helper return. */
int fixture_errno(void) {
	return errno;
}

/* Check raw results, handler selection, signal consumption, restored mask and input. */
int fixture_match(int result, int observed_errno, int selected, const sigset_t *set) {
	sigset_t current, pending;
	/* The native reference owns the expected status and errno values. */
	if (result != expected_result || observed_errno != expected_errno || selected != expected_selected ||
		received[0] != expected_received[0] || received[1] != expected_received[1] ||
		pthread_sigmask(SIG_SETMASK, NULL, &current) != 0 || !same_set(&current, &expected_mask) ||
		!same_set(set, &expected_set) || sigpending(&pending) != 0 ||
		sigismember(&pending, SIGUSR1) != 0 || sigismember(&pending, SIGUSR2) != 0) {
		return 1;
	}
	owned_pending[0] = owned_pending[1] = 0;
	return 0;
}

/* Drain only signals queued by this fixture and restore every acquired native resource. */
int fixture_finish(void) {
	sigset_t pending, singleton, current;
	int failed = 0;
	/* Keep owned pending signals blocked until they can be synchronously consumed. */
	if (mask_changed && pthread_sigmask(SIG_SETMASK, &blocked_mask, NULL) != 0) {
		failed = 1;
	}
	/* The same epilogue handles normal completion, partial installs and pending early exit. */
	for (int index = 0; index < 2; ++index) {
		/* A pending signal is consumed only if a successful preparation acquired it. */
		if (owned_pending[index]) {
			int selected = 0;
			/* Query before waiting so cleanup never waits for a signal that was consumed. */
			if (sigpending(&pending) != 0) {
				failed = 1;
			} else if (sigismember(&pending, numbers[index]) == 1) {
				/* An owned pending singleton can be accepted without running its handler. */
				if (sigemptyset(&singleton) != 0 || sigaddset(&singleton, numbers[index]) != 0 ||
					sigwait(&singleton, &selected) != 0 || selected != numbers[index]) {
					failed = 1;
				}
			}
		}
		/* Restore each installed disposition even if another cleanup step failed. */
		if (installed[index]) {
			struct sigaction restored;
			/* Observe the restored public action fields through the native interface. */
			if (sigaction(numbers[index], &original_actions[index], NULL) != 0 ||
				sigaction(numbers[index], NULL, &restored) != 0 ||
				restored.sa_handler != original_actions[index].sa_handler ||
				(restoration_known[index] &&
					restored.sa_flags != expected_restored_actions[index].sa_flags) ||
				!same_set(&restored.sa_mask, &original_actions[index].sa_mask)) {
				failed = 1;
			}
		}
	}
	/* Both controlled signals were absent initially and must be absent after cleanup. */
	if (mask_changed && (sigpending(&pending) != 0 ||
		sigismember(&pending, SIGUSR1) != 0 || sigismember(&pending, SIGUSR2) != 0)) {
		failed = 1;
	}
	/* Restore and re-query the complete original logical mask after draining owned signals. */
	if (mask_changed && (pthread_sigmask(SIG_SETMASK, &original_mask, NULL) != 0 ||
		pthread_sigmask(SIG_SETMASK, NULL, &current) != 0 || !same_set(&current, &original_mask))) {
		failed = 1;
	}
	return failed;
}
