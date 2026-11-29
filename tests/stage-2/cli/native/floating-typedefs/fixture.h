// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <math.h>
#include <stdbool.h>

typedef float ProbeFloatBase;
typedef ProbeFloatBase ProbeFloat;
typedef double ProbeDouble;
typedef long double ProbeLong;
typedef unsigned long ProbeCount;
typedef const volatile float ProbeConstFloat;
typedef const double ProbeConstDouble;
typedef volatile long double ProbeConstLong;
#if PROBE_EVAL_KIND == 2
typedef double ProbeSwitch;
#elif PROBE_EVAL_KIND == 3
typedef long double ProbeSwitch;
#else
typedef float ProbeSwitch;
#endif

// Keep each pass-through sample in its actual selected C type.
static inline ProbeFloat seed_float(void) { return 1.25f; }
static inline ProbeDouble seed_double(void) { return 1.0 + 0x1p-50; }
static inline ProbeLong seed_long(void) { return 1.0L + 0x1p-60L; }
static inline ProbeCount seed_count(void) { return 42UL; }
static inline ProbeSwitch seed_switch(void) { return 1.0L + 0x1p-60L; }
static inline float_t seed_eval_float(void) { return 1.0L + 0x1p-60L; }
static inline double_t seed_eval_double(void) { return 1.0L + 0x1p-60L; }

// Compare every argument with an independent native result using the same effective settings.
static inline bool matches_float(ProbeFloat value) { return value == seed_float(); }
static inline bool matches_double(ProbeDouble value) { return value == seed_double(); }
static inline bool matches_long(ProbeLong value) { return value == seed_long(); }
static inline bool matches_count(ProbeCount value) { return value == seed_count(); }
static inline bool matches_switch(ProbeSwitch value) { return value == seed_switch(); }
static inline bool matches_eval_float(float_t value) { return value == seed_eval_float(); }
static inline bool matches_eval_double(double_t value) { return value == seed_eval_double(); }

// Native readers and writers use the original floating typedef through their pointer arguments.
static inline bool pointer_float(const ProbeFloat *value) { return matches_float(*value); }
static inline void write_float(ProbeFloat *value) { *value = seed_float(); }

// Deliberately disagree with the Wove signature for exact-prototype rejection.
static inline double wrong_float(void) { return 1.25; }
static inline float wrong_double(void) { return 1.25f; }
static inline double wrong_long(void) { return 1.25; }

static const float raw_float = 1.25f;
// Read a const-qualified native floating value through the declared C parameter type.
static inline bool matches_const_value(const float value) { return value == raw_float; }
