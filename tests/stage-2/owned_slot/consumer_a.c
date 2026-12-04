// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "slot.h"

// Return the one external callback address from a separately compiled consumer.
SlotDrop callback_a(void) { return drop_linked; }

// Drop the caller's actual slot through its public external declaration.
void consume_a(Slot *slot) { drop_linked(slot); }

// Resolve the same external nonowning callback identity in every separately compiled consumer.
SlotDrop borrowed_callback_a(void) { return drop_borrowed; }

// Retire occupancy without reading or destroying the caller's borrowed payload.
void consume_borrowed_a(ValueSlot *slot) { drop_borrowed(slot); }
