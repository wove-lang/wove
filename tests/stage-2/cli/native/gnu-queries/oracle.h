// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdbool.h>
#include <sys/types.h>
#include <unistd.h>
#include <errno.h>
#if defined(WOVE_TEST_TID)
#include <pthread.h>
#include <stdlib.h>
struct TidState { pid_t (*query)(void); bool matched; };
// Compare the Wove call with a native call on this exact thread, without querying PID.
static void *tid_execute(void *data) {
 struct TidState *state=data;
 errno=EDOM;pid_t expected=gettid();int expected_errno=errno;
 errno=EDOM;pid_t observed=state->query();int observed_errno=errno;
 state->matched=observed==expected && observed_errno==expected_errno;
 return NULL;
}
// Check the callback on the calling thread without equating its TID with a process ID.
static inline bool tid_on_main(pid_t (*query)(void)) {
 struct TidState state={query,false};
 (void)tid_execute(&state);
 return state.matched;
}
// Keep callback and state live until the native worker is joined on every returning path.
static inline bool tid_on_worker(pid_t (*query)(void)) {
 struct TidState state={query,false};pthread_t thread;
 if (pthread_create(&thread,NULL,tid_execute,&state)!=0) return false;
 if (pthread_join(thread,NULL)!=0) abort();
 return state.matched;
}
#endif
#if defined(WOVE_TEST_GROUP_MEMBER)
static int expected_member,expected_errno;
// Observe the actual membership query for the caller's unchanged native GID.
static inline void member_prepare(gid_t group) {
 errno=EDOM;expected_member=group_member(group);expected_errno=errno;
}
// Retain the complete native int and errno without assuming membership.
static inline bool member_matches(int result,int error) {
 return result==expected_member && error==expected_errno;
}
#endif
