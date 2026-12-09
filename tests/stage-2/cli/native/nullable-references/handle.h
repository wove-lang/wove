// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_NULLABLE_SESSION_FIXTURE_H
#define WOVE_NULLABLE_SESSION_FIXTURE_H
#include <stdint.h>
#include <stdlib.h>

typedef struct { int32_t value; } fixture_session;
static fixture_session *fixture_active;
static int32_t fixture_created, fixture_dropped, fixture_absent, fixture_present, fixture_effects;

// Native calls must borrow the original still-live allocation.
static inline void fixture_session_require(fixture_session *session) {
    if (session == NULL || session != fixture_active) { abort(); }
}
// Acquire one unrelated project resource with an observable allocation count.
static inline fixture_session *fixture_session_new(int32_t value) {
    if (fixture_active != NULL) { abort(); }
    fixture_session *session = malloc(sizeof *session);
    if (session == NULL) { abort(); }
    session->value = value;
    fixture_active = session;
    ++fixture_created;
    return session;
}
// A real nullable native contract observes absence without borrowing or dropping a resource.
static inline int32_t fixture_session_probe(fixture_session *session) {
    if (session == NULL) { ++fixture_absent; return 17; }
    fixture_session_require(session);
    ++fixture_present;
    return session->value;
}
// A missing acquired pointer is distinct from an absent argument and must still fail a borrow.
static inline fixture_session *fixture_session_empty(void) { return NULL; }
// Hold both argument loans through one native operation.
static inline int32_t fixture_session_pair(fixture_session *left, fixture_session *right) {
    if (left != NULL) { fixture_session_require(left); }
    fixture_session_require(right);
    return right->value;
}
// This native declaration deliberately requires a live non-null resource.
static inline int32_t fixture_session_read(fixture_session *session) {
    fixture_session_require(session);
    return session->value;
}
// Reject duplicate or fabricated drops and release the one owned allocation.
static inline int32_t fixture_session_drop(fixture_session *session) {
    fixture_session_require(session);
    fixture_active = NULL;
    ++fixture_dropped;
    free(session);
    return 0;
}
// Count evaluation of an existing Wove borrow-producing helper.
static inline void fixture_session_effect(void) { ++fixture_effects; }
// Expose the native resource and operation ledger without taking a resource argument.
static inline int32_t fixture_session_created(void) { return fixture_created; }
static inline int32_t fixture_session_dropped(void) { return fixture_dropped; }
static inline int32_t fixture_session_absent(void) { return fixture_absent; }
static inline int32_t fixture_session_present(void) { return fixture_present; }
static inline int32_t fixture_session_effects(void) { return fixture_effects; }
static inline int32_t fixture_session_live(void) { return fixture_active != NULL; }
#endif
