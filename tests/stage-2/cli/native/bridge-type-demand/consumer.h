// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "provider.h"
// The ordinary function has no dependency on the optional result type.
static inline int ordinary(void) { return 42; }
// Only this function needs the provider's 64-bit native type.
static inline uint64_t dependent(void) { return UINT64_C(42); }

// A selected native record demands its field's canonical private type.
typedef struct { uint64_t value; } DemandRecord;
// Return the complete native aggregate without a Wove layout substitute.
static inline DemandRecord record_value(void) { return (DemandRecord){UINT64_C(42)}; }

// Shared nested records retain their native aggregate identity through a forward.
typedef struct { DemandRecord left; DemandRecord right; } DemandPair;
// Return two distinct native subobjects under the same canonical record type.
static inline DemandPair pair_value(void) { return (DemandPair){{UINT64_C(21)}, {UINT64_C(21)}}; }
