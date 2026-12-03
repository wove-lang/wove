// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "slot.h"

// A second unit must resolve the same callback identity rather than a private copy.
SlotDrop callback_b(void) { return drop_linked; }

// Reuse the exact caller slot across unit boundaries and repeated cleanup.
void consume_b(Slot *slot) { drop_linked(slot); }
