// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_PARALLEL_NATIVE_FORMAT_ARGUMENT_H
#define WOVE_PARALLEL_NATIVE_FORMAT_ARGUMENT_H

typedef const char *fixture_format_text;

extern fixture_format_text fixture_translate(fixture_format_text fallback, fixture_format_text pattern)
#ifdef FIXTURE_FORMAT_AMBIGUOUS
    __attribute__((format_arg(2), format_arg(1)));
#else
    __attribute__((format_arg(2)));
#endif
extern fixture_format_text fixture_translate_neighbor(fixture_format_text fallback, fixture_format_text pattern);
extern fixture_format_text fixture_translate(fixture_format_text fallback, fixture_format_text pattern);
int fixture_message_score(int number);

#endif
