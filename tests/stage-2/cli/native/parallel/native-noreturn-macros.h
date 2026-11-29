// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_NATIVE_NORETURN_MACROS_H
#define WOVE_NATIVE_NORETURN_MACROS_H

#define FIXTURE_NORETURN __attribute__((noreturn))
#define FIXTURE_GNU_NORETURN __attribute__((__noreturn__))

#ifdef FIXTURE_REBOUND_NORETURN
#undef FIXTURE_NORETURN
#define FIXTURE_NORETURN
#endif

#ifdef FIXTURE_DROP_NORETURN
extern void fixture_stop(int code);
#else
extern void fixture_stop(int code) FIXTURE_NORETURN;
#endif

#ifdef FIXTURE_DROP_TYPE_NORETURN
typedef void fixture_stop_type(int code);
#else
typedef void fixture_stop_type(int code) FIXTURE_GNU_NORETURN;
#endif

extern fixture_stop_type fixture_other_stop;
struct fixture_callbacks {
	fixture_stop_type *stop;
};

#endif
