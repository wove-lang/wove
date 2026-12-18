// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_NATIVE_OWNER_REFS_H
#define WOVE_NATIVE_OWNER_REFS_H
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct { int32_t value; } fixture_handle;
typedef struct { _Alignas(32) int32_t value; } fixture_storage;
static fixture_handle *handle_slots[8];
static fixture_storage *storage_slots[8];
static int32_t handle_live, handle_drops, storage_live, storage_drops;

// Require every borrowed pointer to identify an original, still live native allocation.
static inline int32_t fixture_handle_index(fixture_handle *handle) {
    for (int32_t i = 0; i < handle_live; ++i) {
        if (handle_slots[i] == handle) { return i; }
    }
    abort();
}
// Failed acquisition returns a genuine missing owner; successful allocation records its address.
static inline fixture_handle *fixture_handle_new(int32_t value) {
    if (value < 0) { return NULL; }
    if (handle_live == 8) { abort(); }
    fixture_handle *handle = malloc(sizeof *handle);
    if (handle == NULL) { abort(); }
    handle->value = value;
    handle_slots[handle_live++] = handle;
    return handle;
}
// Fail with a non-null native sentinel that must never reach drop or read.
static inline fixture_handle *fixture_failed(void) {
    return (fixture_handle *)(intptr_t)-1;
}
// Confirm the original slot kept its exact failure bits before reopening it.
static inline int32_t fixture_retry(fixture_handle **slot) {
    if (*slot != fixture_failed()) { abort(); }
    *slot = fixture_handle_new(42);
    return 0;
}
// Initialization needs the original empty owning slot rather than a borrowed handle value.
static inline int32_t fixture_handle_open(fixture_handle **output, int32_t value) {
    if (*output != NULL) { abort(); }
    *output = fixture_handle_new(value);
    return *output == NULL ? 17 : 0;
}
// Read through the same native pointer supplied by the caller's owner.
static inline int32_t fixture_handle_read(fixture_handle *handle) {
    (void)fixture_handle_index(handle);
    return handle->value;
}
// Mutate the resource without replacing or consuming the owning pointer slot.
static inline int32_t fixture_handle_add(fixture_handle *handle, int32_t amount) {
    (void)fixture_handle_index(handle);
    handle->value += amount;
    return handle->value;
}
// Hold a mutable and a shared loan simultaneously so alias checks have an observable contract.
static inline int32_t fixture_handle_pair(fixture_handle *left, fixture_handle *right) {
    return fixture_handle_add(left, fixture_handle_read(right));
}
// Every owned allocation must be destroyed exactly once by the original owner or explicit consume.
static inline int32_t fixture_handle_drop(fixture_handle *handle) {
    const int32_t index = fixture_handle_index(handle);
    handle_slots[index] = handle_slots[--handle_live];
    ++handle_drops;
    free(handle);
    return 0;
}
// Exercise native failure, same-pointer success and replacement with a distinct live allocation.
static inline fixture_handle *fixture_replace(fixture_handle *base, int32_t value) {
    // Distinguish an unexpected native entry from the pre-call guard.
    if (value == 0) { exit(73); }
    if (value < 0) { return fixture_failed(); }
    if (base && fixture_handle_read(base) == value) { return base; }
    fixture_handle *replacement = fixture_handle_new(value);
    if (base) { fixture_handle_drop(base); }
    return replacement;
}

// Expose native lifetime counters without borrowing another owner.
static inline int32_t fixture_handle_live(void) { return handle_live; }
static inline int32_t fixture_handle_drops(void) { return handle_drops; }

// Storage loans retain the exact aligned object initialized by the native API.
static inline int32_t fixture_storage_index(const fixture_storage *storage) {
    for (int32_t i = 0; i < storage_live; ++i) {
        if (storage_slots[i] == storage) { return i; }
    }
    abort();
}
// A failed fresh initializer leaves storage inactive and ineligible for native destruction.
static inline int32_t fixture_storage_init(fixture_storage *storage, int32_t value) {
    if ((uintptr_t)storage % _Alignof(fixture_storage) != 0 || storage->value != 0) { abort(); }
    if (value < 0) { return 17; }
    if (storage_live == 8) { abort(); }
    storage->value = value;
    storage_slots[storage_live++] = storage;
    return 0;
}
// Observe only registered active storage, never an owner wrapper or a copied object.
static inline int32_t fixture_storage_read(const fixture_storage *storage) {
    (void)fixture_storage_index(storage);
    return storage->value;
}
// An exclusive native loan writes the original object's contents while retaining its activation.
static inline int32_t fixture_storage_add(fixture_storage *storage, int32_t amount) {
    (void)fixture_storage_index(storage);
    storage->value += amount;
    return storage->value;
}
// Concurrent argument loans require disjoint objects when one grants native mutation.
static inline int32_t fixture_storage_pair(fixture_storage *left, const fixture_storage *right) {
    return fixture_storage_add(left, fixture_storage_read(right));
}
// An inactive or duplicate drop aborts instead of allowing a false lifecycle success.
static inline int32_t fixture_storage_drop(fixture_storage *storage) {
    const int32_t index = fixture_storage_index(storage);
    storage_slots[index] = storage_slots[--storage_live];
    storage->value = 0;
    ++storage_drops;
    return 0;
}
// Report whether a helper wrongly changed ownership or dropped an active storage object.
static inline int32_t fixture_storage_live(void) { return storage_live; }
static inline int32_t fixture_storage_drops(void) { return storage_drops; }
// An earlier missing-owner guard must prevent this later argument from running.
static inline int32_t fixture_later(void) { puts("later argument evaluated"); return 99; }
#endif
