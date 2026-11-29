// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
typedef int wgt_number;
static const int wgv_number = (42);
static inline __attribute__((unused)) void wvrt_drop(void* wvrt_item) { (void)wvrt_item; }
int wgf_number(int wgp_value) { wvrt_drop((void*)0); return wgp_value + (42); }
int main(void) { return wgf_number(0); }
