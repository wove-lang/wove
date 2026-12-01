/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "libmain.h"

/* Call the public spelling from the generated header and linked library. */
int main(void) {
	return vocabulary_export();
}
