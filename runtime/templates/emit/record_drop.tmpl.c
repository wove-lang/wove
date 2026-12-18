/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
@member@bool wvrt_drop_live;@initialize@.wvrt_drop_live=true,@guard@
/* A whole-value transfer clears the source slot before its cleanup runs. */
if (wvrt_value->wvrt_drop_live) {
	wvrt_value->wvrt_drop_live = false;
	@hook@(wvrt_value);
}
@end@
@take@__extension__({__auto_type wvrt_value=&@local@;@result@;})@done@
@operation@int32_t (*wvrt_invoke)(wvrt_array *);@operation-end@
@scope@__extension__({
	__auto_type wvrt_source = @source@;
	wvrt_array wvrt_loan = {.wvrt_items=(void *)wvrt_source, .wvrt_length=1,
		.wvrt_element_size=sizeof *wvrt_source, .wvrt_references=1};
	wvrt_array *wvrt_owner = &wvrt_loan;@single-end@
@dispatch-start@uint32_t wvrt_status = @dispatch@(@environment@, &(@handle@){.@storage@ = wvrt_owner});
	wvrt_array_wait_unique(wvrt_owner);
	wvrt_status;
})@scope-end@
@range-start@;
	wvrt_range_loan wvrt_range = {.owner = {.wvrt_items=wvrt_source.wvrt_items,
		.wvrt_length=wvrt_source.wvrt_length, .wvrt_element_size=wvrt_source.wvrt_element_size,
		.wvrt_references=1}, .next=0};
	wvrt_array *wvrt_owner = &wvrt_range.owner;@range-end@
@claim@__extension__({
	wvrt_range_loan *wvrt_range = (wvrt_range_loan *)@descriptor@;
	uint32_t wvrt_index;
	bool wvrt_available = wvrt_range_claim(wvrt_range, &wvrt_index);
	/* A refusal leaves the callback and every slot untouched. */
	if (wvrt_available) {
		wvrt_array *wvrt_owner = &wvrt_range->owner;
		wvrt_mut_slice wvrt_view = {wvrt_owner->wvrt_items, wvrt_owner->wvrt_length, wvrt_owner->wvrt_element_size};
		@visitor@(@context@, @element@);
	}
	wvrt_available;
})@claim-end@
@plain@(void *)((unsigned char *)wvrt_view.wvrt_items + (size_t)wvrt_index * wvrt_view.wvrt_element_size)@plain-end@
@item-start@;
	wvrt_range_loan wvrt_range = {.owner = {.wvrt_items=wvrt_source, .wvrt_length=1,
		.wvrt_element_size=sizeof *wvrt_source, .wvrt_references=1}, .next=0};
	wvrt_array *wvrt_owner = &wvrt_range.owner;@item-end@
