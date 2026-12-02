// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "wove_runtime.h"
// Exercise actual native faults with ordinary and maximum byte coordinates.
int main(int argc, char **argv) {
 (void)argv;
 // A separate child exercises the full unsigned source endpoint without allocating source bytes.
 if (argc > 1) {
  wvrt_optional_require_present_at_span(false, -1, UINT32_MAX, UINT32_MAX);
 }
 wvrt_optional_require_present_at_span(false, 7, 0, 2);
 return 0;
}
