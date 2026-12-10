/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_CALLBACK_SOURCES_H
#define WOVE_CALLBACK_SOURCES_H
#include <stddef.h>
#include <stdint.h>
#include <pthread.h>
#ifdef FIXTURE_REAL
typedef double Value;
#else
typedef int Value;
#endif
typedef int64_t Key;
typedef size_t Count;
#ifdef FIXTURE_WIDE_WIDTH
__extension__ typedef __int128 Width;
#else
typedef int64_t Width;
#endif
typedef uintptr_t Address;
typedef Address (*FixtureCompare)(const void *, const void *);
/* Native fixture values retain the actual selected plain element type. */
static inline Value fixture_value(int value) { return (Value)value; }
/* Preserve the native target width as an explicit caller-supplied operand. */
static inline Width fixture_width(void) { return (Width)sizeof(Value); }
/* Exercise full signed/high-bit widths without an invalid native memory access. */
static inline Width fixture_bad_width(int mode) {
 /* A high word with matching low sizeof bits detects accidental narrowing. */
 if (mode == 1) { return -1; }
#ifdef FIXTURE_WIDE_WIDTH
 return ((Width)1 << 100) + (Width)sizeof(Value);
#else
 return ((Width)1 << 40) + (Width)sizeof(Value);
#endif
}
/* Observe original initialized values through the invocation pointer itself. */
static inline int fixture_read(const Value *value) { return (int)*value; }
/* Observe a copied scalar after the outer source loan ends. */
static inline int fixture_value_read(Value value) { return (int)value; }
/* Return exact pointer bits only as a native observation; Wove gains no dereference authority. */
static inline Address fixture_address(const Value *value) { return (Address)value; }
/* A distinct key has a distinct canonical native type and independent object width. */
static inline int fixture_key_read(const Key *key) { return (int)*key; }
/* Observe a key's original address independently from the element source. */
static inline Address fixture_key_address(const Key *key) { return (Address)key; }
/* A nested native operation reenters a fixed readonly receiver without a captured parent. */
static inline Address fixture_nested(const Value *left, const Value *right, FixtureCompare compare) {
 return compare(left, right);
}
/* Check ordered, reversed and same-address readonly children against the original backing. */
static inline int fixture_apply_direct(void *data, Count count, Width width, FixtureCompare compare) {
 /* This authored zero case performs neither an object access nor any callback invocation. */
 if (count == 0) { return 42; }
 /* Deliberate defensive statuses keep failed compiler-width controls fully defined. */
 if (count != 2 || width != (Width)sizeof(Value)) { return 17; }
 Value *items = (Value *)data;
 /* Each returned address must be the exact original object, including both aliased children. */
 if (compare(&items[0], &items[1]) != (Address)&items[0] ||
     compare(&items[1], &items[0]) != (Address)&items[1] ||
     compare(&items[0], &items[0]) != (Address)&items[0]) { return 18; }
 return items[0] == (Value)7 && items[1] == (Value)9 ? 42 : 19;
}
#ifdef FIXTURE_JOINED
struct FixtureWork { void *data; Count count; Width width; FixtureCompare compare; int result; };
/* Joined entry carries only the native fixture's own local arguments, never a Wove parent grant. */
static inline void *fixture_worker(void *opaque) {
 struct FixtureWork *work = (struct FixtureWork *)opaque;
 work->result = fixture_apply_direct(work->data, work->count, work->width, work->compare);
 return NULL;
}
#endif
/* Preserve the complete raw interface for direct and joined native entry. */
static inline int fixture_apply(void *data, Count count, Width width, FixtureCompare compare) {
#ifdef FIXTURE_JOINED
 struct FixtureWork work = { data, count, width, compare, 0 };
 pthread_t thread;
 /* The outer native operation cannot return until every callback invocation has completed. */
 if (pthread_create(&thread, NULL, fixture_worker, &work) != 0) { return 20; }
 /* Joining establishes completion, not a general claim about arbitrary Wove callback operations. */
 if (pthread_join(thread, NULL) != 0) { return 21; }
 return work.result;
#else
 return fixture_apply_direct(data, count, width, compare);
#endif
}
/* Keep the actual caller count pointer and its post-call native mutation observable. */
static inline int fixture_apply_ref(void *data, Count *count, Width width, FixtureCompare compare) {
 const Count original = *count;
 const int result = fixture_apply(data, original, width, compare);
 *count = original + 1;
 return result;
}
/* A heterogeneous lookup sources its first readonly child from the key, then from the array. */
static inline int fixture_find(const Key *key, const void *data, Count count, Width width, FixtureCompare compare) {
 /* The zero promise leaves both source objects untouched and invokes no callback. */
 if (count == 0) { return 42; }
 /* The wrong-width probe is refused before either source is accessed. */
 if (count != 2 || width != (Width)sizeof(Value)) { return 17; }
 const Value *items = (const Value *)data;
 /* Only the key address can satisfy the independent K source role. */
 if (compare(key, &items[0]) != (Address)key || compare(key, &items[1]) != (Address)key) { return 18; }
 return *key == (Key)17 ? 42 : 19;
}
#endif
