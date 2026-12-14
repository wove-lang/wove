// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "wove_runtime.h"
#include <string.h>
#include <errno.h>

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

// Bounded typed search preserves full-width counts, errno and the zero-read boundary.
static int bounded_zero_contract(bool missing_backing) {
 int32_t values[] = {65536, 0};
 wvrt_slice view = {.wvrt_items = values, .wvrt_length = 2, .wvrt_element_size = sizeof(int32_t)};
 errno = 73;
 // A large unsigned native count must permit termination before the view ends.
 if (WVRT_C_BOUNDED_ZERO(int32_t, view, WVRT_C_ZERO_COUNT(UINT64_MAX, 7, 11, 19), 7, 23, 29) != 1 || errno != 73) {
  return 1;
 }
 view.wvrt_length = 1;
 // Reaching the count requires no source terminator or extra element access.
 if (WVRT_C_BOUNDED_ZERO(int32_t, view, WVRT_C_ZERO_COUNT(1, 7, 11, 19), 7, 23, 29) != 1) {
  return 2;
 }
 view.wvrt_length = 0;
 view.wvrt_items = missing_backing ? NULL : values + 2;
 // The nonnull one-past pointer is valid backing but cannot supply an element load.
 if (WVRT_C_BOUNDED_ZERO(int32_t, view, WVRT_C_ZERO_COUNT(0, 7, 11, 19), 7, 23, 29) != 0 || errno != 73) {
  return 3;
 }
 return 42;
}

// Exercise actual native faults with ordinary and maximum byte coordinates.
int main(int argc, char **argv) {
 // Count zero retains backing obligations while suppressing all typed source reads.
 if (argc > 1 && strcmp(argv[1], "bounded-zero") == 0) return bounded_zero_contract(false);
 // Missing original backing fails at the source span even when the count is zero.
 if (argc > 1 && strcmp(argv[1], "bounded-zero-missing") == 0) return bounded_zero_contract(true);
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
