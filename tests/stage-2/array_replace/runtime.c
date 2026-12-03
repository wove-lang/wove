// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "wove_runtime.h"
#include <stdlib.h>
#include <string.h>

typedef struct { uint32_t identity; } Owner;
WVRT_DECLARE_OWNED_SLOT(Owner, Slot);
static Slot slots[] = {{true, {1}}, {true, {2}}, {true, {3}}};
static struct { Slot wvrt_items[2]; } fixed = {{{true, {1}}, {true, {2}}}};
static unsigned drops[5];
static unsigned mode;

// Track the identity transferred through an erased slot, without allocation or private compiler names.
static void drop_owner(Owner *owner) {
	if (owner->identity >= 5 || ++drops[owner->identity] != 1) { _Exit(90); }
}

// Match the existing wrapped-slot destructor contract used by runtime array helpers.
static void drop_slot(void *value) {
	Slot *slot = value;
	if (slot->wvrt_live) { drop_owner(&slot->wvrt_value); slot->wvrt_live = false; }
}

// A trap must release the captured input once while preserving old values and occupancy.
static void verify_failure(void) {
	if (drops[4] != 1 || drops[1] || drops[2] || drops[3] ||
		slots[0].wvrt_value.identity != 1 || slots[1].wvrt_value.identity != 2 ||
		slots[2].wvrt_value.identity != 3 || fixed.wvrt_items[0].wvrt_value.identity != 1 ||
		fixed.wvrt_items[1].wvrt_value.identity != 2 ||
		slots[1].wvrt_live != (mode != 2) || fixed.wvrt_items[1].wvrt_live != (mode != 4)) {
		_Exit(91);
	}
}

// Exercise real bounds/vacancy traps separately from successful same-slot ownership transfer.
int main(int argc, char **argv) {
	mode = argc == 2 ? (unsigned)(argv[1][0] - '0') : 0;
	wvrt_mut_slice view = {slots, 3, sizeof(Slot)};
	if (mode != 0) {
		if (atexit(verify_failure) != 0) { return 92; }
		if (mode == 2) { slots[1].wvrt_live = false; }
		if (mode == 4) { fixed.wvrt_items[1].wvrt_live = false; }
		if (mode <= 2) {
			Owner old = wvrt_owned_array_replace(Slot, drop_slot, view, mode == 1 ? 3 : 1,
				((Owner){4}), 7, 11, 22);
			(void)old;
		} else {
			Owner old = WVRT_INLINE_ARRAY_EXCHANGE(&fixed, 2, mode == 3 ? 2 : 1,
				((Owner){4}), drop_owner, 7, 11, 22);
			(void)old;
		}
		return 93;
	}
	Owner old = wvrt_owned_array_replace(Slot, drop_slot, view, 1, ((Owner){4}), 7, 11, 22);
	if (old.identity != 2 || slots[1].wvrt_value.identity != 4 || !slots[1].wvrt_live ||
		slots[0].wvrt_value.identity != 1 || slots[2].wvrt_value.identity != 3 ||
		view.wvrt_length != 3 || drops[2] || drops[4]) { return 1; }
	Owner next = wvrt_owned_array_replace(Slot, drop_slot, view, 1, old, 7, 11, 22);
	if (next.identity != 4 || slots[1].wvrt_value.identity != 2 || !slots[1].wvrt_live ||
		drops[2] || drops[4]) { return 2; }
	int32_t values[] = {7, 8, 9};
	int32_t previous = wvrt_array_replace_value(int32_t, ((wvrt_mut_slice){values, 3, sizeof(int32_t)}),
		2, 42, 7, 11, 22);
	if (previous != 9 || values[0] != 7 || values[1] != 8 || values[2] != 42) { return 3; }
	return 0;
}
