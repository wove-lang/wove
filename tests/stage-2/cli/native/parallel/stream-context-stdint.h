// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#pragma clang system_header
#include_next <stdint.h>

// Rebind only in the authored stream context after its native declarations exist.
// Independent runtime compilations keep the ordinary stdio declarations.
#if defined(STREAM_REBIND_ANY_DEPTH) && defined(WOVE_FIXTURE_STREAM_VIEWS_H)
#undef stdout
#define stdout stderr
#endif
