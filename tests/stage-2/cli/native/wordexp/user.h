// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_FIXTURE_WORDEXP_USER_H
#define WOVE_FIXTURE_WORDEXP_USER_H
#include <wordexp.h>

// Model the enum spelling used by glibc without changing any native callable.
#if defined(WOVE_TEST_NOSYS_ENUM) && defined(__APPLE__)
#undef WRDE_NOSYS
enum { WRDE_NOSYS = -17 };
#endif
#endif
