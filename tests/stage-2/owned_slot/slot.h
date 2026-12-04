// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_TEST_OWNED_SLOT_H
#define WOVE_TEST_OWNED_SLOT_H
#include "wove_runtime.h"

typedef struct { wvrt_array *bytes; } Child;
typedef struct { Child child; uint32_t identity; } Owner;
WVRT_DECLARE_OWNED_SLOT(Owner, Slot);
typedef void (*SlotDrop)(void *);
extern void drop_linked(void *slot);
Owner make_owner(uint32_t identity);
void destroy_owner(Owner *owner);
uint32_t drop_count(void);
SlotDrop callback_a(void);
SlotDrop callback_b(void);
void consume_a(Slot *slot);
void consume_b(Slot *slot);
void exercise_combined(void);
typedef struct { const int *bytes; } Borrowed;
WVRT_DECLARE_VALUE_SLOT(Borrowed, ValueSlot);
WVRT_DECLARE_OWNED_SLOT(Borrowed, LegacyValueCodec);
_Static_assert(sizeof(ValueSlot) == sizeof(LegacyValueCodec), "occupied codec size");
_Static_assert(_Alignof(ValueSlot) == _Alignof(LegacyValueCodec), "occupied codec alignment");
_Static_assert(offsetof(ValueSlot, wvrt_value) == offsetof(LegacyValueCodec, wvrt_value), "occupied payload offset");
extern void drop_borrowed(void *slot);
SlotDrop borrowed_callback_a(void);
SlotDrop borrowed_callback_b(void);
void consume_borrowed_a(ValueSlot *slot);
void consume_borrowed_b(ValueSlot *slot);
void exercise_borrowed_combined(const int *backing);
#endif
