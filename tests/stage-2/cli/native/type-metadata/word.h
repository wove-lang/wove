// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_COMPOSITIONAL_METADATA_WORD_H
#define WOVE_COMPOSITIONAL_METADATA_WORD_H

typedef unsigned short fixture_word;

// Keep the real native alias and element count visible to the prototype check.
static inline void fixture_update_words(fixture_word words[3])
{
	words[0] += 4;
	words[2] += 3;
}

#endif
