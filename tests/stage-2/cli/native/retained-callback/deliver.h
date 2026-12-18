// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <pthread.h>
#include <stdlib.h>

union value { int number; void *address; };
typedef struct { void (*notify)(union value); } dispatch;

// Invoke the copied callback from a distinct, joined thread.
static void *send_value(void *arg) {
    const dispatch *entry = arg;
    entry->notify((union value){.number = 42});
    return NULL;
}

// Keep the table alive until both invocations have completed.
static inline int deliver(dispatch entry) {
    if (!entry.notify) return 1;
    entry.notify((union value){.number = 42});
    pthread_t thread;
    if (pthread_create(&thread, NULL, send_value, &entry)) return 2;
    if (pthread_join(thread, NULL)) abort();
    return 42;
}
