// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <dlfcn.h>
// Query only actual native declaration availability, as in the shared header runner.
void fixture_declaration(void) { (void)&dlmopen; }
