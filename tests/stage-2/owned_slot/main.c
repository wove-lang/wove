// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "slot.h"
#include <stdlib.h>

static wvrt_array *borrowed_rows;

// Runtime-failure controls release their descriptor without ever owning the stack backing.
static void release_borrowed_rows(void) {
	wvrt_array_drop(borrowed_rows);
	borrowed_rows = NULL;
}

// Exercise the neutral codec through real allocation, guarded reads, copying, replacement, removal and cleanup.
static int exercise_borrowed(unsigned mode) {
	int backing = 42;
	int other = 21;
	if (borrowed_callback_a() != borrowed_callback_b() || borrowed_callback_a() != drop_borrowed) { return 9; }
	ValueSlot empty;
	empty.wvrt_live = false;
	consume_borrowed_a(&empty);
	consume_borrowed_b(&empty);
	if (empty.wvrt_live || drop_count() != 5) { return 10; }
	exercise_borrowed_combined(&backing);
	borrowed_rows = wvrt_owned_array_new(ValueSlot, borrowed_callback_a(), 2, 7, 11, 22);
	if (atexit(release_borrowed_rows) != 0) { return 11; }
	wvrt_mut_slice view = wvrt_array_borrow_mut(borrowed_rows);
	if (((ValueSlot *)borrowed_rows->wvrt_items)[0].wvrt_live ||
		((ValueSlot *)borrowed_rows->wvrt_items)[1].wvrt_live) { return 12; }
	// Every failure checks bounds or occupancy before reading an uninitialized borrowed payload.
	if (mode != 0) {
		if (mode == 1 || mode == 4) {
			const Borrowed *value = wvrt_owned_array_borrow(ValueSlot, wvrt_array_borrow_shared(borrowed_rows),
				mode == 4 ? 2 : 1, 7, 11, 22);
			(void)value;
		} else if (mode == 2) {
			Borrowed value = wvrt_owned_array_remove(ValueSlot, borrowed_rows, 1, 7, 11, 22);
			(void)value;
		} else {
			Borrowed value = wvrt_owned_array_replace(ValueSlot, borrowed_callback_b(), view, 1,
				((Borrowed){&other}), 7, 11, 22);
			(void)value;
		}
		return 13;
	}
	wvrt_owned_array_store(ValueSlot, borrowed_callback_b(), view, 0, ((Borrowed){&backing}), 7, 11, 22);
	wvrt_owned_array_store(ValueSlot, drop_borrowed, view, 1, ((Borrowed){&other}), 7, 11, 22);
	Borrowed copied = *wvrt_owned_array_borrow(ValueSlot, wvrt_array_borrow_shared(borrowed_rows), 0, 7, 11, 22);
	Borrowed previous = wvrt_owned_array_replace(ValueSlot, drop_borrowed, view, 0, ((Borrowed){&other}), 7, 11, 22);
	if (copied.bytes != &backing || previous.bytes != &backing) { return 14; }
	wvrt_array_reserve_at_span(borrowed_rows, 8, 7, 11, 22);
	wvrt_array_truncate_at_span(borrowed_rows, 1, 7, 11, 22);
	Borrowed removed = wvrt_owned_array_remove(ValueSlot, borrowed_rows, 0, 7, 11, 22);
	if (removed.bytes != &other || borrowed_rows->wvrt_length != 0) { return 15; }
	release_borrowed_rows();
	if (*copied.bytes != 42 || *previous.bytes != 42 || *removed.bytes != 21 || drop_count() != 5) { return 16; }
	return 0;
}

// Cover shared callback identity, empty/live slots and real owning-container cleanup.
int main(int argc, char **argv) {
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
	if (drop_count() != 5) { return 8; }
	return exercise_borrowed(argc == 2 ? (unsigned)(argv[1][0] - '0') : 0);
}
