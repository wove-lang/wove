// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_FIXTURE_UNUSED_DIAGNOSTIC_PROTOTYPE_H
#define WOVE_FIXTURE_UNUSED_DIAGNOSTIC_PROTOTYPE_H

int fixture_uncertified_control(int value);

extern int fixture_uncertified(int value);
#if defined(FIXTURE_DIAGNOSTIC_FORCE)
__attribute__((weak))
#endif
__attribute__((returns_twice, deprecated, availability(macos, introduced=10.15)))
extern int fixture_uncertified(int value);
extern int fixture_uncertified(int value);

#if defined(FIXTURE_DIAGNOSTIC_FORWARD)
static inline int fixture_diagnostic_forward(int value) {
    return fixture_uncertified(value);
}
#endif

#endif
