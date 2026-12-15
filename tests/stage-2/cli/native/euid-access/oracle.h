// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdbool.h>
#include <unistd.h>
bool effective_setup(void);
bool effective_cleanup(void);
void effective_prepare(const char *path,int mode);
bool effective_matches(int result,int observed_errno);
