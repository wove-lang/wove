/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#include "out-library.h"

/* Link the logging entry without sending messages. */
int main(void) {
	void (*log_message)(int32_t, va_list) = Log;
	return log_message == 0;
}
