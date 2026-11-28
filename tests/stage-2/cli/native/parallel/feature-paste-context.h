// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#define __BASE_FILE(part) __BASE_FILE_ ## part
enum { FIXTURE_PATH_SIZE = sizeof(__BASE_FILE(_)) };
