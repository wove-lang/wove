// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "../../../runtime/wove_runtime.h"

typedef struct {
	char **paths;
	size_t count;
	size_t offset;
} wove_test_string_vector;

// Compile production macro calls before the runtime definitions in the same unit.
void wove_test_unsigned_vector_macros(wvrt_slice rows) {
	wvrt_c_storage *owner = WVRT_CSTR_VECTOR_ALLOC(wove_test_string_vector,
		offset, 0, -1, UINT32_MAX, UINT32_MAX);
	(void)WVRT_CSTR_VECTOR_VIEW(wove_test_string_vector, paths, count, offset,
		owner, -1, UINT32_MAX, UINT32_MAX);
	(void)WVRT_CSTR_VECTOR_LOAD(rows, 0u, -1, UINT32_MAX, UINT32_MAX);
	wvrt_c_storage_free(owner);
}

#include "../../../runtime/wove_runtime.c"
