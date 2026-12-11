// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "wove_runtime.h"
#include <string.h>

typedef struct prepared_tail { uint32_t count; unsigned char data[]; } prepared_tail;

// Preparation preserves the original pointer, failed-attempt evidence, native report and inactive state.
static int preparation_preserves_state(void) {
 wvrt_c_storage *storage = WVRT_C_TAIL_ALLOC(prepared_tail, count, data, 4, 7, 11, 19);
 prepared_tail *original = wvrt_c_storage_data(storage);
 original->count = 37;
 wvrt_c_storage_finish_init(storage, 7);
 prepared_tail *prepared = wvrt_c_storage_prepare_data(storage, 7, 11, 19);
 if (prepared != original || prepared->count != 37 || wvrt_c_storage_active(storage)) return 1;
 wvrt_c_storage_init_read_access(storage, 7, 11, 19);
 wvrt_c_storage_free(storage);
 return 42;
}

// Exercise actual native faults with ordinary and maximum byte coordinates.
int main(int argc, char **argv) {
 // The same ABI guard must not reset tail counts or failed initialization evidence.
 if (argc > 1 && strcmp(argv[1], "prepare") == 0) return preparation_preserves_state();
 // A separate child exercises the full unsigned source endpoint without allocating source bytes.
 if (argc > 1) {
  wvrt_optional_require_present_at_span(false, -1, UINT32_MAX, UINT32_MAX);
 }
 wvrt_optional_require_present_at_span(false, 7, 0, 2);
 return 0;
}
