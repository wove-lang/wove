// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
static inline int wvrt_tls(void) { static _Thread_local int value; return ++value; }
int main(void) { return wvrt_tls(); }
