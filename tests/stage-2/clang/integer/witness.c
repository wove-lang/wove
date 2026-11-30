// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#if CARRIER_MODE == 1
#define CARRIER unsigned long
#elif CARRIER_MODE == 2
typedef signed char Carrier;
#define CARRIER Carrier
#elif CARRIER_MODE == 3
#define CARRIER _Bool
#elif CARRIER_MODE == 4
enum Enumeration { item = 1 };
#define CARRIER enum Enumeration
#elif CARRIER_MODE == 5
typedef enum Enumeration { item = 1 } First;
typedef First Second;
typedef const Second Carrier;
#define CARRIER Carrier
#elif CARRIER_MODE == 6
typedef enum { item = 1 } Carrier;
#define CARRIER Carrier
#elif CARRIER_MODE == 7
typedef unsigned _BitInt(65) Carrier;
#define CARRIER Carrier
#elif CARRIER_MODE == 8
typedef unsigned __int128 Carrier;
#define CARRIER Carrier
#elif CARRIER_MODE == 9
typedef const volatile unsigned long First;
typedef First Carrier;
#define CARRIER Carrier
#else
typedef unsigned long enum_count_t;
#define CARRIER enum_count_t
#endif

typedef CARRIER wvpr_native_scalar_types_test00_carrier_1;
enum wvpr_native_scalar_types_test00 {
	wvpr_native_scalar_kind_test00_1 = sizeof(*((wvpr_native_scalar_types_test00_carrier_1*)0) | *((wvpr_native_scalar_types_test00_carrier_1*)0)) ? 1 : 0
};
