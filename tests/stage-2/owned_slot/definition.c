// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "slot.h"
#include <stdlib.h>

static wvrt_array *expected[6];
static uint32_t drops[6];
static uint32_t total;

// Capture original nested backing so every callback must destroy the exact input once.
Owner make_owner(uint32_t identity) {
	if (identity == 0 || identity >= 6 || expected[identity] != NULL) { abort(); }
	wvrt_array *bytes = wvrt_array_new(identity, 1, 1, (wvrt_location){0, 0, 0});
	expected[identity] = bytes;
	return (Owner){{bytes}, identity};
}

// Destroy nested ownership only after checking its original address and identity.
void destroy_owner(Owner *owner) {
	if (owner->identity == 0 || owner->identity >= 6 ||
		owner->child.bytes != expected[owner->identity] || ++drops[owner->identity] != 1) { abort(); }
	wvrt_array_drop(owner->child.bytes);
	++total;
}

// Keep one external callback definition after the header's sole slot declaration.
WVRT_DEFINE_LINKED_OWNED_SLOT_BODY(Owner, Slot, drop_linked, destroy_owner)

// Exercise the two pre-existing combined interfaces with distinct private layouts.
WVRT_DEFINE_OWNED_SLOT(Owner, PrivateSlot, drop_private, destroy_owner)
WVRT_DEFINE_LINKED_OWNED_SLOT(Owner, CombinedSlot, drop_combined, destroy_owner)

// Repeated cleanup of combined helpers must retain their existing live-flag behavior.
void exercise_combined(void) {
	PrivateSlot first = {true, make_owner(4)};
	CombinedSlot second = {true, make_owner(5)};
	drop_private(&first);
	drop_private(&first);
	drop_combined(&second);
	drop_combined(&second);
	if (first.wvrt_live || second.wvrt_live) { abort(); }
}

// Expose an exact cleanup count without exposing object representation.
uint32_t drop_count(void) { return total; }

// Define the shared nonowning callback after its sole exact header declaration.
WVRT_DEFINE_LINKED_VALUE_SLOT_BODY(Borrowed, ValueSlot, drop_borrowed)
WVRT_DEFINE_VALUE_SLOT(Borrowed, PrivateValueSlot, drop_private_value)
WVRT_DEFINE_LINKED_VALUE_SLOT(Borrowed, CombinedValueSlot, drop_combined_value)

// Empty payload fields remain unread; populated borrowed pointers survive repeated callback retirement.
void exercise_borrowed_combined(const int *backing) {
	PrivateValueSlot empty;
	empty.wvrt_live = false;
	drop_private_value(&empty);
	PrivateValueSlot first = {true, {backing}};
	CombinedValueSlot second = {true, {backing}};
	drop_private_value(&first);
	drop_private_value(&first);
	drop_combined_value(&second);
	drop_combined_value(&second);
	if (empty.wvrt_live || first.wvrt_live || second.wvrt_live ||
		first.wvrt_value.bytes != backing || second.wvrt_value.bytes != backing) { abort(); }
}
