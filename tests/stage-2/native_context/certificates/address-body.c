// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
typedef int (*wgt_callback)(void);
static inline int wvrt_tick(void) { return 42; }
wgt_callback wgf0_pointer(void) { return wvrt_tick; }
