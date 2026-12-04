// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_FIXTURE_INTEGER_MACRO_H
#define WOVE_FIXTURE_INTEGER_MACRO_H

#include <stdbool.h>

static unsigned int fixture_suffix_calls[5];
static unsigned int fixture_mix_calls;
static unsigned int fixture_bounded_calls;

// Native token pasting distinguishes each required normalized literal spelling.
#define fixture_suffix_18446744073709551615 (++fixture_suffix_calls[0], 18446744073709551615ULL)
#define fixture_suffix_42 (++fixture_suffix_calls[1], 42ULL)
#define fixture_suffix_0xaBCD (++fixture_suffix_calls[2], 0xaBCDULL)
#define fixture_suffix_0x2a (++fixture_suffix_calls[3], 0x2aULL)
#define fixture_suffix_0 (++fixture_suffix_calls[4], 0ULL)
#define FIXTURE_SUFFIX(value) (fixture_suffix_##value)
#define FIXTURE_SIGNED(value) ((int)(value))
#define FIXTURE_SMALL(value) ((int)(value))
#define fixture_mix_0x10 0x10ULL
#define FIXTURE_MIX(value, first, ignored) (++fixture_mix_calls, (fixture_mix_##value) + (first) + (first))
#define FIXTURE_REPEAT(first, second) ((int)(first) + (first) + (second))
#define fixture_bounded_1(data) ((int)((const unsigned char *)(data))[0])
#define FIXTURE_BOUNDED(data, count) (++fixture_bounded_calls, fixture_bounded_##count(data))
#define FIXTURE_WRONG_RESULT(value) (value ## ULL)

// Require every original literal call to reach its distinct native selector once.
static inline bool fixture_literals_complete(void)
{
    return fixture_suffix_calls[0] == 1 && fixture_suffix_calls[1] == 1 &&
        fixture_suffix_calls[2] == 1 && fixture_suffix_calls[3] == 1 &&
        fixture_suffix_calls[4] == 1 && fixture_mix_calls == 1 && fixture_bounded_calls == 1;
}

#endif
