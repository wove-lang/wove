// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
static inline const char *wvrt_string(void) { return "identity"; }
int main(void) { return wvrt_string()[0]; }
