/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "oracle.h"
#include <errno.h>
#include <limits.h>
#include <unistd.h>

static int actual[2] = {-1, -1}, reference[2] = {-1, -1};
static int acquired, released, expected_status, expected_errno;
static fd_set expected_read, expected_write, expected_error;
static struct timeval expected_timeout;

#if defined(__APPLE__) || defined(_POSIX_C_SOURCE) || defined(_GNU_SOURCE)
#include <pthread.h>
static const struct timespec zero_stamp = {0, 0};
static sigset_t original_mask, blocked_mask, wait_mask;
static struct sigaction original_action;
static int mask_changed, action_changed, pending_owned;
static volatile sig_atomic_t delivered;

/* Compare logical membership, including invalid/reserved results, without opaque padding. */
static int same_mask(const sigset_t *left, const sigset_t *right) {
    const int saved_errno = errno;
    int equal = 1;
    /* Native storage bounds the representable membership queries. */
    for (size_t number = 1; number <= sizeof(sigset_t) * CHAR_BIT; ++number) {
        /* Preserve the native meaning of every representable membership result. */
        if (sigismember(left, (int)number) != sigismember(right, (int)number)) {
            equal = 0;
        }
    }
    errno = saved_errno;
    return equal;
}

/* Keep signal delivery inside async-signal-safe scalar state. */
static void record_signal(int number) {
    /* Only the signal owned by this private caller-thread fixture may mark delivery. */
    if (number == SIGUSR1) {
        delivered = 1;
    }
}

/* Save caller state before blocking and installing the private signal disposition. */
int fixture_signal_begin(sigset_t *mask) {
    sigset_t pending;
    struct sigaction action = {0};
    /* Refuse preexisting pending state instead of consuming another owner's signal. */
    if (pthread_sigmask(SIG_SETMASK, NULL, &original_mask) != 0 ||
        sigpending(&pending) != 0 || sigismember(&pending, SIGUSR1) != 0) {
        return 0;
    }
    blocked_mask = original_mask;
    wait_mask = original_mask;
    /* Prepare the temporary unblocked mask and block the signal before queuing anything. */
    if (sigaddset(&blocked_mask, SIGUSR1) != 0 || sigdelset(&wait_mask, SIGUSR1) != 0 ||
        pthread_sigmask(SIG_SETMASK, &blocked_mask, NULL) != 0) {
        return 0;
    }
    mask_changed = 1;
    action.sa_handler = record_signal;
    /* Track every successfully changed piece for partial-setup cleanup. */
    if (sigemptyset(&action.sa_mask) != 0 || sigaction(SIGUSR1, &action, &original_action) != 0) {
        return 0;
    }
    action_changed = 1;
    *mask = wait_mask;
    return 1;
}

/* Queue one caller-thread signal while it is blocked, then leave errno ready for pselect. */
int fixture_signal_queue(void) {
    delivered = 0;
    /* pthread_kill cannot accidentally deliver the owned signal to another runtime thread. */
    if (pthread_kill(pthread_self(), SIGUSR1) != 0) {
        return 0;
    }
    pending_owned = 1;
    errno = 0;
    return 1;
}

/* Compare the Wove wait with an independent C wait and verify restored caller mask. */
int fixture_signal_compare(int status, const struct timespec *timeout) {
    const int actual_errno = errno;
    const int actual_delivered = delivered;
    sigset_t restored;
    int equal = status == -1 && actual_errno == EINTR && actual_delivered == 1;
    pending_owned = !actual_delivered;
    /* The kernel must have restored the blocked mask before returning to Wove. */
    if (pthread_sigmask(SIG_SETMASK, NULL, &restored) != 0 ||
        !same_mask(&restored, &blocked_mask) || timeout->tv_sec != 0 || timeout->tv_nsec != 1000000) {
        return 0;
    }
    /* Do not queue another reference signal if actual delivery or restoration failed. */
    if (!equal || !fixture_signal_queue()) {
        return 0;
    }
    const struct timespec reference_timeout = {0, 1000000};
    const int reference_status = pselect(0, NULL, NULL, NULL, &reference_timeout, &wait_mask);
    const int reference_errno = errno;
    pending_owned = !delivered;
    /* Compare native status/errno, delivery and unchanged const timeout independently. */
    return reference_status == status && reference_errno == actual_errno && delivered == actual_delivered &&
        reference_timeout.tv_sec == timeout->tv_sec && reference_timeout.tv_nsec == timeout->tv_nsec &&
        pthread_sigmask(SIG_SETMASK, NULL, &restored) == 0 && same_mask(&restored, &blocked_mask);
}
#endif

/* Acquire disjoint private pipes, retaining every successful descriptor for cleanup. */
int fixture_open(int partial) {
    /* A forced first-pair exit exercises partial initialization without leaking ownership. */
    if (pipe(actual) != 0) {
        return 0;
    }
    acquired += 2;
    /* Never pass an out-of-range descriptor into a native FD_* macro. */
    if (actual[0] < 0 || actual[0] >= FD_SETSIZE || actual[1] < 0 || actual[1] >= FD_SETSIZE) {
        return 0;
    }
    /* Keep a distinct observable partial-setup result for the Wove exit control. */
    if (partial) {
        return 2;
    }
    /* The C reference must never share readiness storage or descriptors with Wove. */
    if (pipe(reference) != 0) {
        return 0;
    }
    acquired += 2;
    /* Validate before constructing the reference descriptor sets too. */
    if (reference[0] < 0 || reference[0] >= FD_SETSIZE || reference[1] < 0 || reference[1] >= FD_SETSIZE) {
        return 0;
    }
    return 1;
}

/* Return the caller-owned valid reader index without changing native state. */
int fixture_reader(void) { return actual[0]; }

/* Return the caller-owned valid writer index without changing native state. */
int fixture_writer(void) { return actual[1]; }

/* The native descriptor bound is one past the largest selected actual descriptor. */
int fixture_bound(void) { return (actual[0] > actual[1] ? actual[0] : actual[1]) + 1; }

/* Run the independent reference before the Wove call, leaving errno unmodified by helpers. */
int fixture_prepare(int step) {
    const int bound = (reference[0] > reference[1] ? reference[0] : reference[1]) + 1;
    FD_ZERO(&expected_read);
    FD_ZERO(&expected_write);
    FD_ZERO(&expected_error);
    expected_timeout = (struct timeval){0, step == 4 ? 1000 : 0};
    /* Populate only the exact sets requested by this step. */
    if (step == 0 || step == 2 || step == 6) {
        FD_SET(reference[0], &expected_read);
        FD_SET(reference[1], &expected_write);
        FD_SET(reference[0], &expected_error);
    } else if (step == 3 || step == 7) {
        FD_SET(reference[0], &expected_read);
    }
    /* Each independent pipe receives its own byte; readiness waits never consume it. */
    if (step == 2 || step == 6) {
        const unsigned char actual_byte = 42, reference_byte = 17;
        /* Failed setup leaves every acquired descriptor available to ordinary cleanup. */
        if (write(actual[1], &actual_byte, 1) != 1 || write(reference[1], &reference_byte, 1) != 1) {
            return 0;
        }
    }
    errno = 0;
    /* These shapes independently exercise full-present, cleared, null and timeout-only waits. */
    if (step < 3) {
        expected_status = select(bound, &expected_read, &expected_write, &expected_error, &expected_timeout);
    } else if (step == 3) {
        expected_status = select(bound, &expected_read, NULL, NULL, NULL);
    } else if (step == 4) {
        expected_status = select(0, NULL, NULL, NULL, &expected_timeout);
    } else if (step == 5) {
        expected_status = select(-1, NULL, NULL, NULL, NULL);
#if defined(__APPLE__) || defined(_POSIX_C_SOURCE) || defined(_GNU_SOURCE)
    } else if (step == 6) {
        sigset_t empty;
        /* Match the Wove call's independent nonnull empty mask with every set present. */
        if (sigemptyset(&empty) != 0) {
            return 0;
        }
        expected_status = pselect(bound, &expected_read, &expected_write, &expected_error, &zero_stamp, &empty);
    } else if (step == 7) {
        expected_status = pselect(bound, &expected_read, NULL, NULL, NULL, NULL);
    } else if (step == 8) {
        expected_status = pselect(-1, NULL, NULL, NULL, NULL, NULL);
    } else if (step == 9) {
        sigset_t empty;
        /* The native reference owns its separate empty mask and const timeout. */
        if (sigemptyset(&empty) != 0) {
            return 0;
        }
        expected_status = pselect(0, NULL, NULL, NULL, &zero_stamp, &empty);
#endif
    } else {
        return 0;
    }
    expected_errno = errno;
    errno = 0;
    return 1;
}

/* Compare logical readiness after remapping only the two independent pipe descriptors. */
static int same_ready(const fd_set *actual_set, const fd_set *reference_set) {
    /* All other valid indices must remain clear, independent of opaque native padding. */
    for (int descriptor = 0; descriptor < FD_SETSIZE; ++descriptor) {
        const int expected = descriptor == actual[0] ? !!FD_ISSET(reference[0], reference_set) :
            descriptor == actual[1] ? !!FD_ISSET(reference[1], reference_set) : 0;
        /* FD_ISSET returns native truth values, not necessarily exactly one. */
        if (!!FD_ISSET(descriptor, actual_set) != expected) {
            return 0;
        }
    }
    return 1;
}

/* Keep error outputs undefined and compare successful mutation only where libc specifies it. */
int fixture_compare(int step, int status, const fd_set *read, const fd_set *write,
    const fd_set *error, const struct timeval *timeout, const struct timespec *stamp) {
    const int actual_errno = errno;
    /* Status and errno must be read before any other native operation. */
    if (status != expected_status || actual_errno != expected_errno) {
        return 0;
    }
    /* Native errors do not promise initialized descriptor-set or timeout outputs. */
    if (status < 0) {
        return 1;
    }
    /* Successful calls preserve set membership through logical, padding-free comparison. */
    if (!same_ready(read, &expected_read) || !same_ready(write, &expected_write) ||
        !same_ready(error, &expected_error)) {
        return 0;
    }
    /* Only the nonnull mutable select timeout may change under native rules. */
    if (step < 3 || step == 4) {
        return timeout->tv_sec == expected_timeout.tv_sec && timeout->tv_usec == expected_timeout.tv_usec;
    }
    return stamp->tv_sec == 0 && stamp->tv_nsec == 0;
}

/* Release each acquired descriptor once and restore only signal state owned by this fixture. */
int fixture_cleanup(void) {
    int ok = 1;
#if defined(__APPLE__) || defined(_POSIX_C_SOURCE) || defined(_GNU_SOURCE)
    /* Drain only our undelivered caller-thread signal before restoring its original disposition. */
    if (pending_owned && action_changed) {
        struct timespec timeout = {0, 1000000};
        delivered = 0;
        (void)pselect(0, NULL, NULL, NULL, &timeout, &wait_mask);
        /* A failed drain must never expose an owned pending signal to the original action. */
        if (!delivered) {
            ok = 0;
        } else {
            pending_owned = 0;
        }
    }
    /* Partial signal initialization tracks mask and action independently. */
    if (action_changed && !pending_owned) {
        struct sigaction restored;
        const int flags = SA_SIGINFO | SA_RESTART;
        ok &= sigaction(SIGUSR1, &original_action, NULL) == 0;
        /* Check public disposition state without freezing kernel-private flag bits or padding. */
        if (sigaction(SIGUSR1, NULL, &restored) != 0 ||
            !same_mask(&restored.sa_mask, &original_action.sa_mask) ||
            (restored.sa_flags & flags) != (original_action.sa_flags & flags)) {
            ok = 0;
        } else if (original_action.sa_flags & SA_SIGINFO) {
            ok &= restored.sa_sigaction == original_action.sa_sigaction;
        } else {
            ok &= restored.sa_handler == original_action.sa_handler;
        }
        action_changed = 0;
    }
    /* Restore the caller's complete original mask after removing owned pending work. */
    if (mask_changed && !pending_owned) {
        sigset_t restored;
        ok &= pthread_sigmask(SIG_SETMASK, &original_mask, NULL) == 0;
        ok &= pthread_sigmask(SIG_SETMASK, NULL, &restored) == 0 && same_mask(&restored, &original_mask);
        mask_changed = 0;
    }
#endif
    int *pairs[] = {actual, reference};
    /* Visit each private pair, including a setup that stopped after the first pair. */
    for (unsigned pair = 0; pair < 2; ++pair) {
        /* Each nonnegative slot represents exactly one outstanding owned descriptor. */
        for (unsigned end = 0; end < 2; ++end) {
            /* Mark ownership released exactly once, even when native close reports an error. */
            if (pairs[pair][end] >= 0) {
                ok &= close(pairs[pair][end]) == 0;
                pairs[pair][end] = -1;
                ++released;
            }
        }
    }
    return ok && released == acquired;
}
