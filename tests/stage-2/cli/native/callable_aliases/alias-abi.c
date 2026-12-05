// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Internal module headers use the compilation unit's linkage and runtime context.
#define WOVE_MODULE_FUNCTION
#include "wove_runtime.h"

#include WOVE_ALIAS_HEADER

typedef int32_t (*alias_unary_t)(int32_t);
typedef int32_t (*alias_acceptor_t)(alias_unary_t, int32_t);

_Static_assert(_Generic(&WOVE_ALIAS_VALUE, alias_unary_t: 1, default: 0),
	"the same-spelled value keeps its unary scalar signature");
_Static_assert(_Generic(&WOVE_ALIAS_INLINE, alias_acceptor_t: 1, default: 0),
	"the inline callable signature keeps its native function-pointer ABI");
_Static_assert(_Generic(&WOVE_ALIAS_LOCAL, alias_acceptor_t: 1, default: 0),
	"the local callable alias keeps the exact native function-pointer ABI");
_Static_assert(_Generic(&WOVE_ALIAS_FORWARD, alias_acceptor_t: 1, default: 0),
	"forwarding preserves the local alias carrier ABI");
_Static_assert(_Generic(&WOVE_ALIAS_IMPORTED, alias_acceptor_t: 1, default: 0),
	"the imported callable alias shares that exact native carrier ABI");
