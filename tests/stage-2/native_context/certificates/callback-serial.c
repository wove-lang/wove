// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
static inline __attribute__((unused)) void wvrt_drop(void *item) { (void)item; }
int main(void) { wvrt_drop((void *)0); return 42; }
