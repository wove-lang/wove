/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_PREPARED_NATIVE_FIELDS_H
#define WOVE_PREPARED_NATIVE_FIELDS_H
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
typedef struct fixture_item {
 const unsigned char *endpoint;
 uint32_t count;
 struct fixture_item *original;
 uint32_t position;
 unsigned char previous;
 bool active;
} fixture_item;
static uint32_t fixture_init_count, fixture_drop_count, fixture_bad_drop_count, fixture_index_count;
/* Observe the originally stored pointer before completing an initialization attempt. */
static inline int32_t fixture_init(fixture_item *item, const unsigned char *source,
 uint32_t length, uint32_t position, bool succeed) {
 ++fixture_init_count;
 /* Bounds precede original-pointer arithmetic, including null-backed empty sources. */
 if (position > length || item->endpoint != (position == 0 ? source : source + position)) return 19;
 item->original = item;
 item->position = position;
 item->previous = position == 0 ? 0 : source[position - 1];
 item->count = 73;
 item->active = succeed;
 return succeed ? 0 : 7;
}
/* Inspect a completed failed or successful attempt through the declared diagnostic mode. */
static inline uint32_t fixture_diagnostic(const fixture_item *item) {
 return item->original == item ? item->count : 0;
}
/* Read the heap-backed source during actual reverse-order native cleanup. */
static inline void fixture_drop(fixture_item *item) {
 /* Address identity, lender lifetime and exactly-once cleanup are independent contracts. */
 if (item->original != item || !item->active ||
  (item->position != 0 && item->endpoint[-1] != item->previous)) ++fixture_bad_drop_count;
 else ++fixture_drop_count;
 item->active = false;
}
/* Make cursor-index evaluation observable without producing or wrapping a pointer. */
static inline uint32_t fixture_index(void) { ++fixture_index_count; return 4; }
/* Count the once-only constructor input evaluation. */
static inline uint32_t fixture_calls(void) { return fixture_index_count; }
/* Count actual active-object destructor calls. */
static inline uint32_t fixture_drops(void) { return fixture_drop_count; }
/* Report wrong addresses, duplicate cleanup or damaged source bytes. */
static inline uint32_t fixture_bad_drops(void) { return fixture_bad_drop_count; }
/* A closed transport test must never enter this native function. */
static inline void fixture_forbidden(fixture_item *item) { (void)item; puts("unexpected owner consumer"); }
/* A rejected consumed-target RHS must not reach a later field store. */
static inline uint32_t fixture_consume_index(fixture_item *item) { (void)item; return 0; }
/* Prove RHS evaluation finishes before an inactive-state destination guard. */
static inline uint32_t fixture_guard_index(uint32_t index) { puts("index evaluated"); return index; }
/* A complete preparation frontier must reject an unrelated ordinary owner loan. */
static inline int32_t fixture_mixed(fixture_item *item, const fixture_item *other) { (void)item; (void)other; return 0; }
/* Initialize an unprepared owner through its unchanged ordinary lifecycle contract. */
static inline int32_t fixture_plain(fixture_item *item) {
 item->endpoint = NULL;
 item->original = item;
 item->position = 0;
 item->count = 79;
 item->active = true;
 return 0;
}
/* An ordinary unprepared active owner retains its existing shared native call. */
static inline uint32_t fixture_plain_read(const fixture_item *item) { return item->original == item ? item->count : 0; }
#define FIXTURE_PREPARED 67
#define FIXTURE_SAME_VALUE 67
static int32_t FIXTURE_MUTABLE = FIXTURE_PREPARED;
static const int32_t FIXTURE_READONLY = FIXTURE_PREPARED;
/* Return the same native value without supplying its constant declaration identity. */
static inline int32_t fixture_selector(void) { return FIXTURE_MUTABLE; }
/* Inspect only the caller's original prepared pointer; the complete raw signature remains caller supplied. */
static inline uint32_t fixture_query(int32_t selector, const fixture_item *item,
 const unsigned char *source, uint32_t length, uint32_t position) {
 /* Explicit absent-owner policy is independent of every prepared pointer proof. */
 if (item == NULL) return 11;
 /* The bridge author selects the permitted prepared consumer; native C owns its actual semantics. */
 if (selector == FIXTURE_PREPARED) {
  /* Check the same address and original bytes with the separately supplied native input bound. */
  if (position > length || item->endpoint != (position == 0 ? source : source + position)) return 0;
  return item->endpoint != NULL && (position == 0 || item->endpoint[-1] == source[position - 1]) ? 91 : 0;
 }
 return fixture_diagnostic(item);
}
/* A completed failed initializer can replace the member, invalidating its old construction fact. */
static inline int32_t fixture_init_clear(fixture_item *item) {
 item->endpoint = NULL;
 item->original = item;
 item->count = 73;
 item->active = false;
 return 7;
}
/* A native interior-result promise retains its exact source window, without claiming Cursor.at construction. */
static inline const unsigned char *fixture_opaque(const unsigned char *source,
 uint32_t length, uint32_t position) {
 /* Native semantics keep this pointer within the independently supplied byte extent. */
 if (position > length) return NULL;
 return position == 0 ? source : source + position;
}
#endif
