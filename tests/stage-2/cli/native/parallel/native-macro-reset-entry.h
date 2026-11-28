// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef FIXTURE_HEADER_ENTRY
#error The entry macro must be installed before including this header.
#endif

#undef FIXTURE_HEADER_ENTRY
#undef FIXTURE_UNSET_MODE
#undef FIXTURE_PREVIOUS_MODE
#define FIXTURE_PREVIOUS_MODE 1
