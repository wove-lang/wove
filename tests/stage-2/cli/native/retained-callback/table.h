// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

struct callbacks {
    int (*first)(int);
    int (*second)(long *);
};

// Invoke the non-null member of the caller's table.
static inline int invoke(struct callbacks table, int value) {
    if (table.first) return table.first(value);
    long counter = value;
    return table.second(&counter) == 0 ? (int)counter : -1;
}
