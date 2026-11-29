// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "native-format-argument.h"

#include <stdio.h>
#include <stdlib.h>

fixture_format_text fixture_translate(fixture_format_text fallback, fixture_format_text pattern)
{
    (void)fallback;
    return pattern;
}

int fixture_message_score(int number)
{
    char text[32];
    int length = snprintf(text, sizeof text, fixture_translate("%s", "%d"), number);
    return length < 0 || (size_t)length >= sizeof text ? -1 : atoi(text);
}
