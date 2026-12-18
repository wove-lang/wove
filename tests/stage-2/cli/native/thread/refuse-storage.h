/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#ifndef WOVE_TEST_REFUSE_STORAGE_H
#define WOVE_TEST_REFUSE_STORAGE_H

#include <stdlib.h>

void refuse_descriptor(void);
void refuse_object(void);
void *try_descriptor(size_t size);
void *try_object(size_t count, size_t size);
void release_descriptor(void *pointer);

#define malloc try_descriptor
#define calloc try_object
#define free release_descriptor
#endif
