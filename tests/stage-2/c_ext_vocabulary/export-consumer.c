/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "libmain.h"

/* Check the public function type in the existing native compilation. */
_Static_assert(_Generic(&vocabulary_export,
	int32_t (*)(void): 1,
	default: 0), "vocabulary_export must have the int32_t(void) ABI");

/* Call the public spelling from the generated header and linked library. */
int main(void) {
	return vocabulary_export();
}
