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
