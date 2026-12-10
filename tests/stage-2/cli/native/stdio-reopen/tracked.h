// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef FREOPEN_TRACKED_H
#define FREOPEN_TRACKED_H
#include <stdio.h>
int fixture_fclose(FILE *stream);
#define fclose fixture_fclose
#endif
