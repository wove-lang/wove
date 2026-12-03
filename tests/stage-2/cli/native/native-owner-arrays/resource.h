/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_OWNER_ARRAY_RESOURCE_H
#define WOVE_OWNER_ARRAY_RESOURCE_H
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct fixture_resource { uint32_t identity; int32_t value; } fixture_resource;
typedef fixture_resource *fixture_resource_alias;
static fixture_resource *fixture_resources[128];
static uint32_t fixture_drop_counts[128];
static uint32_t fixture_created, fixture_dropped;

/* Require every remaining allocation to have been retired before process exit. */
static void fixture_audit(void) {
    if (fixture_created != fixture_dropped) { abort(); }
    /* A moved pointer keeps the original allocation identity, never a cloned resource. */
    for (uint32_t i = 0; i < 128; ++i) {
        if (fixture_resources[i] != NULL) { abort(); }
    }
}

/* Register a final audit once, before the first owner can be acquired. */
static inline void fixture_start(void) {
    if (atexit(fixture_audit) != 0) { abort(); }
}

/* A real absent acquisition returns null; every successful identity is unique. */
static inline fixture_resource *fixture_new(uint32_t identity, int32_t value) {
    if (identity == 0) { return NULL; }
    if (identity >= 128 || fixture_resources[identity] != NULL || fixture_drop_counts[identity] != 0) { abort(); }
    fixture_resource *resource = malloc(sizeof *resource);
    if (resource == NULL) { abort(); }
    resource->identity = identity;
    resource->value = value;
    fixture_resources[identity] = resource;
    ++fixture_created;
    return resource;
}

/* Initialize only the caller's original, already empty pointer slot. */
static inline int32_t fixture_open(fixture_resource **output, uint32_t identity, int32_t value) {
    if (*output != NULL) { abort(); }
    *output = fixture_new(identity, value);
    return *output == NULL ? -1 : 0;
}

/* Observe only a live allocation at its original native pointer. */
static inline int32_t fixture_read(fixture_resource *resource) {
    if (resource == NULL || resource->identity >= 128 || fixture_resources[resource->identity] != resource) { abort(); }
    return resource->value;
}

/* Mutate through the original resource while keeping its owner identity unchanged. */
static inline int32_t fixture_add(fixture_resource *resource, int32_t amount) {
    (void)fixture_read(resource);
    resource->value += amount;
    return resource->value;
}

/* Expose the tracked identity without converting a native pointer to a guessed integer representation. */
static inline uint32_t fixture_identity(fixture_resource *resource) {
    (void)fixture_read(resource);
    return resource->identity;
}

/* Null, invalid, duplicate, or copied-resource destruction fails instead of producing a false success. */
static inline int32_t fixture_drop(fixture_resource *resource) {
    (void)fixture_read(resource);
    const uint32_t identity = resource->identity;
    fixture_resources[identity] = NULL;
    ++fixture_drop_counts[identity];
    ++fixture_dropped;
    free(resource);
    return 0;
}

/* Report individual lifetime events independently of any borrowed owner. */
static inline uint32_t fixture_drops(uint32_t identity) {
    if (identity >= 128) { abort(); }
    return fixture_drop_counts[identity];
}

/* Read the live balance so early-exit cleanup can be checked after its scope has ended. */
static inline uint32_t fixture_live(void) { return fixture_created - fixture_dropped; }

/* Return the real registered resource identity through its declared dependent descriptor. */
static inline uint32_t fixture_descriptor(fixture_resource *resource, bool available) {
    (void)fixture_read(resource);
    return available ? resource->identity : 0;
}

/* A descriptor can be read only while the resource that created it remains live. */
static inline int32_t fixture_descriptor_read(uint32_t descriptor) {
    if (descriptor == 0 || descriptor >= 128 || fixture_resources[descriptor] == NULL) { abort(); }
    return fixture_read(fixture_resources[descriptor]);
}

/* Simultaneous mutable and shared arguments make overlap checks observable. */
static inline int32_t fixture_pair(fixture_resource *left, fixture_resource *right) {
    return fixture_add(left, fixture_read(right));
}

/* A later argument must not invalidate an already borrowed resource. */
static inline int32_t fixture_later(fixture_resource *resource, int32_t later) {
    return fixture_read(resource) + later;
}
#endif
