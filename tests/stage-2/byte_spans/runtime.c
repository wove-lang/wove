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

// Distinct published predicate objects cannot share evidence; invalidation preserves native backing and lifecycle.
static int init_bit_contract_identity(void) {
 static const unsigned char selected = 0;
 static const unsigned char unrelated = 0;
 wvrt_c_storage *storage = wvrt_c_storage_new(sizeof(uint64_t), _Alignof(uint64_t), 7, 11, 19);
 void *original = wvrt_c_storage_data(storage);
 wvrt_c_storage_init_check(storage, 7, 11, 19);
 wvrt_c_storage_init_prepare(storage);
 wvrt_c_storage_stage_init_bit(storage, &selected, true);
 wvrt_c_storage_finish_init(storage, 0);
 // Matching and unrelated object addresses must select different evidence.
 if (!wvrt_c_storage_init_bit_set(storage, &selected, 7, 11, 19) ||
  wvrt_c_storage_init_bit_set(storage, &unrelated, 7, 11, 19)) {
  return 1;
 }
 wvrt_c_storage_invalidate_init_bit(storage);
 // Invalidation changes evidence alone, preserving active original native backing.
 if (!wvrt_c_storage_active(storage) || wvrt_c_storage_data(storage) != original ||
  wvrt_c_storage_init_bit_set(storage, &selected, 7, 11, 19)) {
  return 2;
 }
 wvrt_c_storage_free(storage);
 storage = wvrt_c_storage_new(sizeof(uint64_t), _Alignof(uint64_t), 7, 11, 19);
 wvrt_c_storage_init_prepare(storage);
 wvrt_c_storage_finish_init(storage, 0);
 if (wvrt_c_storage_init_bit_set(storage, &selected, 7, 11, 19)) { return 3; }
 wvrt_c_storage_free(storage);
 return 42;
}

// Exercise actual native faults with ordinary and maximum byte coordinates.
int main(int argc, char **argv) {
 // The exact predicate object identity is independent of activation and raw object backing.
 if (argc > 1 && strcmp(argv[1], "init-bit") == 0) return init_bit_contract_identity();
 // The same ABI guard must not reset tail counts or failed initialization evidence.
 if (argc > 1 && strcmp(argv[1], "prepare") == 0) return preparation_preserves_state();
 // A separate child exercises the full unsigned source endpoint without allocating source bytes.
 if (argc > 1) {
  wvrt_optional_require_present_at_span(false, -1, UINT32_MAX, UINT32_MAX);
 }
 wvrt_optional_require_present_at_span(false, 7, 0, 2);
 return 0;
}
