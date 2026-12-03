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
#endif
