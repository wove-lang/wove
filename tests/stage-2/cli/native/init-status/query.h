// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef FIXTURE_QUERY_H
#define FIXTURE_QUERY_H
#include <stddef.h>
#include <stdint.h>
typedef struct { int32_t value; } sample;

// Only this initializer certifies the current contents for queries.
static inline int capture(sample *item) { item->value = 42; return 0; }
#define SAMPLE_READY 42
// Only a successful selection of the declared value restores read eligibility.
static inline int set_sample(int choice, sample *item) {
 if (choice < 0) { return 1; }
 item->value = choice;
 return 0;
}
// Observe the initialized value through a shared loan.
static inline int read_sample(const sample *item) { return item->value; }
// A plain initializer does not establish a captured observation.
static inline int plain(sample *item) { item->value = 1; return 0; }
// Clear an initialized observation without destroying the storage.
static inline void clear_sample(sample *item) { item->value = 0; }
// Finish the original storage in place.
static inline void finish_sample(sample *item) { item->value = 0; }
// A failed retry leaves both previous outputs untouched.
static inline int query(const sample *item, int fail, const void **address, size_t *count) {
 if (fail) { return 7; }
 *address = &item->value;
 *count = (size_t)item->value;
 return 0;
}
#endif
