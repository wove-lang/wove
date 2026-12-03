// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "slot.h"

// Cover shared callback identity, empty/live slots and real owning-container cleanup.
int main(void) {
	if (callback_a() != callback_b() || callback_a() != drop_linked) { return 1; }
	Slot empty = {false, {0}};
	consume_a(&empty);
	consume_b(&empty);
	if (drop_count() != 0 || empty.wvrt_live) { return 2; }
	Slot populated = {true, make_owner(1)};
	wvrt_array *original = populated.wvrt_value.child.bytes;
	consume_a(&populated);
	consume_b(&populated);
	if (drop_count() != 1 || populated.wvrt_live || populated.wvrt_value.child.bytes != original) { return 3; }
	wvrt_array *none = wvrt_owned_array_new(Slot, drop_linked, 0, 0, 0, 0);
	wvrt_array_drop(none);
	if (drop_count() != 1) { return 4; }
	wvrt_array *rows = wvrt_owned_array_new(Slot, callback_a(), 2, 0, 0, 0);
	wvrt_mut_slice view = wvrt_array_borrow_mut(rows);
	Owner first = make_owner(2);
	Owner second = make_owner(3);
	wvrt_owned_array_store(Slot, callback_b(), view, 0, first, 0, 0, 0);
	wvrt_owned_array_store(Slot, drop_linked, view, 1, second, 0, 0, 0);
	const Owner *borrowed = wvrt_owned_array_borrow(Slot, wvrt_array_borrow_shared(rows), 0, 0, 0, 0);
	if (borrowed->child.bytes != first.child.bytes) { return 5; }
	Owner taken = wvrt_owned_array_take(Slot, view, 0, 0, 0, 0);
	if (taken.child.bytes != first.child.bytes || taken.identity != 2) { return 6; }
	destroy_owner(&taken);
	wvrt_array_drop(rows);
	if (drop_count() != 3) { return 7; }
	exercise_combined();
	return drop_count() == 5 ? 0 : 8;
}
