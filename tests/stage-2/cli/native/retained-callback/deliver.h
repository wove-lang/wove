// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <pthread.h>
#include <stdlib.h>

union value { int number; void *address; };
enum { NONE, SIGNAL, THREAD };
typedef struct {
    int kind;
    int code;
    union value value;
    void (*notify)(union value);
    void *attributes;
} dispatch;

// Invoke the copied callback from a distinct, joined thread.
static void *send_value(void *arg) {
    const dispatch *entry = arg;
    entry->notify(entry->value);
    return NULL;
}

// Keep the table alive until both invocations have completed.
static inline int deliver(const dispatch *input) {
    dispatch entry = *input;
    if (entry.kind != THREAD || !entry.notify || entry.attributes) return 1;
    entry.notify(entry.value);
    pthread_t thread;
    if (pthread_create(&thread, NULL, send_value, &entry)) return 2;
    if (pthread_join(thread, NULL)) abort();
    return 42;
}
