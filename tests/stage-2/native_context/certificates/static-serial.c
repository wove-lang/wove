// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
static inline int wvrt_tick(void) { static int count; return ++count; }
int wgf0_left(void) { return wvrt_tick(); }
int main(void) { return wgf0_left() + wvrt_tick(); }
