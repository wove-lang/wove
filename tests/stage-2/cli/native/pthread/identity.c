/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "identity-oracle.h"
#include <assert.h>
#include <stddef.h>
static pthread_mutex_t guard = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t changed = PTHREAD_COND_INITIALIZER;
static pthread_t handle;
static pthread_t peer;
static int ready;
static int stopping;
/* Keep the peer alive until the external native driver completes every comparison. */
static void *worker(void *unused) {
 (void)unused;
 assert(pthread_mutex_lock(&guard) == 0);
 peer = pthread_self();
 ready = 1;
 assert(pthread_cond_signal(&changed) == 0);
 /* A spurious wake does not release the externally owned peer. */
 while (!stopping) {
  assert(pthread_cond_wait(&changed, &guard) == 0);
 }
 assert(pthread_mutex_unlock(&guard) == 0);
 return NULL;
}
/* Expose a copy of the live peer identity without transferring any lifecycle right. */
pthread_t screen_peer(void) {
 return peer;
}
/* The native driver alone creates the peer and waits for its own identity observation. */
int screen_start(void) {
 int status = pthread_create(&handle, NULL, worker, NULL);
 /* An unsuccessful creation leaves no thread to stop or join. */
 if (status != 0) {
  return status;
 }
 assert(pthread_mutex_lock(&guard) == 0);
 /* Wait until the peer has entered the guarded live interval. */
 while (!ready) {
  assert(pthread_cond_wait(&changed, &guard) == 0);
 }
 assert(pthread_mutex_unlock(&guard) == 0);
 assert(pthread_equal(handle, peer) != 0);
 return 0;
}
/* Only the native driver ends the live interval and consumes its join right. */
int screen_stop(void) {
 assert(pthread_mutex_lock(&guard) == 0);
 stopping = 1;
 assert(pthread_cond_signal(&changed) == 0);
 assert(pthread_mutex_unlock(&guard) == 0);
 int status = pthread_join(handle, NULL);
 assert(pthread_cond_destroy(&changed) == 0);
 assert(pthread_mutex_destroy(&guard) == 0);
 return status;
}

/* Compare only live identities and return the actual native integer result. */
int screen_expected(int which) {
 pthread_t self = pthread_self();
 /* Keep the native comparison operation responsible for identity semantics. */
 switch (which) {
  case 0: return pthread_equal(self, self);
  case 1: return pthread_equal(peer, peer);
  case 2: return pthread_equal(self, peer);
  default: return pthread_equal(peer, self);
 }
}
