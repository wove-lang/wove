/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#ifndef WOVE_FIXED_OPERAND_FIXTURE_H
#define WOVE_FIXED_OPERAND_FIXTURE_H
#include <stdint.h>

typedef int32_t FixtureItem;
enum { FIXTURE_VALID = 7 };
#if defined(FIXTURE_MISSING)
/* The function remains present while its selected operand is absent. */
#elif defined(FIXTURE_WRONG_TYPE)
#define FIXTURE_ITEM "wrong"
#elif defined(FIXTURE_NONCONSTANT)
extern FixtureItem fixture_runtime_item;
#define FIXTURE_ITEM fixture_runtime_item
#else
enum { FIXTURE_ITEM = 7 };
#endif

#if defined(FIXTURE_WRONG_NULL_TYPE)
typedef intptr_t FixturePointer;
#else
typedef int *FixturePointer;
#endif

#if defined(FIXTURE_WRONG_POINTER)
#define FIXTURE_POINTER 7
#else
#define FIXTURE_POINTER "present"
#endif

/* Return the selected item without changing the availability of the function. */
#ifndef FIXTURE_FUNCTION_MISSING
static inline int32_t fixture_pick(FixtureItem value) { return value; }
#endif
/* Keep two hidden operands in distinct C argument positions. */
static inline int32_t fixture_pair(FixtureItem left, FixtureItem right) { return left + right; }
/* Accept a null only through the header's actual native typedef. */
static inline int32_t fixture_null(FixturePointer value) { return value == 0 ? 7 : 0; }
/* The fixed pointer keeps its native qualifiers. */
static inline int32_t fixture_pointer(const char *value) { return value != 0 ? 7 : 0; }
#endif
