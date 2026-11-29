// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

typedef unsigned short fixture_word;

// Update two positions through the exact native element pointer.
static inline void fixture_update_words(fixture_word words[3])
{
	words[0] += 4;
	words[2] += 3;
}
