// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_NATIVE_BUILTIN_FEATURES_H
#define WOVE_NATIVE_BUILTIN_FEATURES_H

# define FIXTURE_FEATURE_ATTRIBUTE(x) __has_attribute (x)
#define FIXTURE_FEATURE_BUILTIN(x) __has_builtin(x)
#define FIXTURE_FEATURE_EXTENSION(x) __has_extension(x)
#define FIXTURE_FEATURE_LANGUAGE(x) __has_feature(x)

#ifdef FIXTURE_REBOUND_FEATURE
#undef FIXTURE_FEATURE_ATTRIBUTE
#define FIXTURE_FEATURE_ATTRIBUTE(x) __has_attribute(x)
#endif

#ifdef __has_c_attribute
#define FIXTURE_FEATURE_C_ATTRIBUTE(x) __has_c_attribute(x)
enum { FIXTURE_C_ATTRIBUTE_VERSION = FIXTURE_FEATURE_C_ATTRIBUTE(deprecated) };
#endif

#ifdef __has_constexpr_builtin
#define FIXTURE_FEATURE_CONSTEXPR(x) __has_constexpr_builtin(x)
enum { FIXTURE_CONSTEXPR_AVAILABLE = FIXTURE_FEATURE_CONSTEXPR(__builtin_fmax) };
#endif

#ifdef FIXTURE_UNOBSERVED_FEATURE
#define FIXTURE_UNOBSERVED(x) __has_attribute(x)
#endif

// A real feature-gated declaration is shared by both contexts.
#if FIXTURE_FEATURE_ATTRIBUTE(unused) && FIXTURE_FEATURE_BUILTIN(__builtin_trap) && FIXTURE_FEATURE_EXTENSION(c_generic_selections) && FIXTURE_FEATURE_LANGUAGE(c_static_assert) && !FIXTURE_FEATURE_ATTRIBUTE(wove_fixture_missing_attribute)
enum { FIXTURE_INPUT = 34 };
#else
enum { FIXTURE_INPUT = 33 };
#endif

#if defined(FIXTURE_CHANGED_FEATURE) && __has_include("unit-0000000.c")
#if FIXTURE_FEATURE_ATTRIBUTE(unused)
extern int (fixture_ordinary_score)(int value) __attribute__((cold));
#endif
#else
extern int (fixture_ordinary_score)(int value);
#endif

#define fixture_ordinary_score(value) ((value) + 8)

#endif
