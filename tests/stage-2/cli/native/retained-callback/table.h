// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

struct callbacks {
    int (*first)(int);
    int (*second)(int);
};

// Invoke the non-null member of the caller's table.
static inline int invoke(struct callbacks table, int value) {
    return table.first ? table.first(value) : table.second(value);
}
