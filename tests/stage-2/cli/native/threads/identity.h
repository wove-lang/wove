/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_TEST_THREAD_IDENTITY_H
#define WOVE_TEST_THREAD_IDENTITY_H
#include <errno.h>
#include <stdbool.h>
#include <stdlib.h>
#include <threads.h>

typedef struct fixture_thread_identity {
 mtx_t lock;
 cnd_t changed;
 thrd_t peer, peer_current;
 int original_errno, seed;
 bool lock_ready, condition_ready, created, ready, stop, failed;
 bool seen[2][6];
} fixture_thread_identity;
static int identity_live, identity_drops, identity_joins, identity_restores;
static thrd_t (*volatile identity_reference_current)(void) = thrd_current;
static int (*volatile identity_reference_equal)(thrd_t, thrd_t) = thrd_equal;

/* Keep the peer alive until its owner explicitly stops it; the outer runner bounds any test hang. */
static int identity_peer_main(void *opaque)
{
 fixture_thread_identity *context = opaque;
 if (mtx_lock(&context->lock) != thrd_success) { abort(); }
 context->peer_current = thrd_current();
 context->ready = true;
 if (cnd_broadcast(&context->changed) != thrd_success) { abort(); }
 while (!context->stop && !context->failed) {
  if (cnd_wait(&context->changed, &context->lock) != thrd_success) { abort(); }
 }
 int result = context->failed ? 2 : 0;
 if (mtx_unlock(&context->lock) != thrd_success) { abort(); }
 return result;
}

/* Signal and join the owned peer before destroying synchronization storage or freeing its context. */
static inline void identity_drop(fixture_thread_identity *context)
{
 bool restored = true;
 if (context->created) {
  /* A failed native synchronization primitive cannot safely release a live worker's backing. */
  if (mtx_lock(&context->lock) != thrd_success) { abort(); }
  context->stop = true;
  if (cnd_broadcast(&context->changed) != thrd_success) { abort(); }
  if (mtx_unlock(&context->lock) != thrd_success) { abort(); }
  int result = -1;
  bool joined = thrd_join(context->peer, &result) == thrd_success;
  if (!joined) { abort(); }
  identity_joins += joined;
  restored = joined && result == 0 && !context->failed && restored;
 }
 if (context->condition_ready) { cnd_destroy(&context->changed); }
 if (context->lock_ready) { mtx_destroy(&context->lock); }
 int saved_errno = context->original_errno;
 identity_drops++;
 identity_restores += restored;
 identity_live--;
 free(context);
 errno = saved_errno;
}

/* Force cleanup both before peer creation and after a live peer has published its native identity. */
static inline fixture_thread_identity *identity_new(int fail)
{
 int saved_errno = errno;
 fixture_thread_identity *context = calloc(1, sizeof(*context));
 if (context == NULL) { errno = saved_errno; return NULL; }
 identity_live++;
 context->original_errno = saved_errno;
 if (mtx_init(&context->lock, mtx_plain) != thrd_success) { identity_drop(context); return NULL; }
 context->lock_ready = true;
 if (fail == 1) { identity_drop(context); return NULL; }
 if (cnd_init(&context->changed) != thrd_success) { identity_drop(context); return NULL; }
 context->condition_ready = true;
 if (thrd_create(&context->peer, identity_peer_main, context) != thrd_success) {
  identity_drop(context); return NULL;
 }
 context->created = true;
 if (mtx_lock(&context->lock) != thrd_success) { identity_drop(context); return NULL; }
 while (!context->ready && !context->failed) {
  if (cnd_wait(&context->changed, &context->lock) != thrd_success) { context->failed = true; }
 }
 bool ready = context->ready && !context->failed;
 if (mtx_unlock(&context->lock) != thrd_success) { ready = false; }
 if (!ready || fail == 2) { identity_drop(context); return NULL; }
 errno = saved_errno;
 return context;
}

/* Both stored native identities refer to the same still-owned peer throughout the client scope. */
static inline thrd_t identity_peer(const fixture_thread_identity *context)
{
 return context->peer_current;
}

/* Match initial errno without creating an ID, extending its lifetime or replacing native equality. */
static inline bool identity_prepare(fixture_thread_identity *context, int seed)
{
 if (seed < 0 || seed > 1 || mtx_lock(&context->lock) != thrd_success) { return false; }
 bool valid = context->ready && !context->failed && !context->stop;
 if (mtx_unlock(&context->lock) != thrd_success || !valid) { return false; }
 context->seed = seed;
 errno = seed == 0 ? EDOM : ERANGE;
 return true;
}

/* Verify current-ID transport against an independently obtained native ID and native equality. */
static inline bool identity_observe_current(fixture_thread_identity *context, int operation,
 thrd_t actual, int actual_errno)
{
 int seed = context->seed;
 if (operation < 0 || operation > 1 || context->seen[seed][operation]) { return false; }
 if (!identity_prepare(context, seed)) { return false; }
 thrd_t expected = identity_reference_current();
 int expected_errno = errno;
 if (!identity_reference_equal(actual, expected) || actual_errno != expected_errno) { return false; }
 context->seen[seed][operation] = true;
 return true;
}

/* Compare all current/peer pairings to native calls using independently produced reference IDs. */
static inline bool identity_observe_equal(fixture_thread_identity *context, int operation,
 thrd_t actual_left, thrd_t actual_right, int actual, int actual_errno)
{
 int seed = context->seed;
 if (operation < 2 || operation >= 6 || context->seen[seed][operation]) { return false; }
 thrd_t current = identity_reference_current();
 thrd_t left = operation >= 4 ? context->peer : current;
 thrd_t right = operation == 3 || operation == 5 ? context->peer_current : current;
 /* Prove argument transport independently, rather than comparing two equally corrupted peer IDs. */
 if (!identity_reference_equal(actual_left, left) || !identity_reference_equal(actual_right, right)) { return false; }
 if (!identity_prepare(context, seed)) { return false; }
 int expected = identity_reference_equal(left, right);
 int expected_errno = errno;
 if (actual != expected || actual_errno != expected_errno) { return false; }
 context->seen[seed][operation] = true;
 return true;
}

/* Require both complete seeded observations, or the first two typed ID calls on early return. */
static inline bool identity_complete(const fixture_thread_identity *context, bool early)
{
 for (int seed = 0; seed < 2; seed++) {
  for (int operation = 0; operation < 6; operation++) {
   bool expected = !early || (seed == 0 && operation < 2);
   if (context->seen[seed][operation] != expected) { return false; }
  }
 }
 return true;
}

/* Every created peer is joined once before storage release, including forced partial and early exits. */
static inline bool identity_clean(int drops, int joins)
{
 return identity_live == 0 && identity_drops == drops && identity_restores == drops
  && identity_joins == joins;
}
#endif
