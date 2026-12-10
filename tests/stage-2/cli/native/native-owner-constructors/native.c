// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "native.h"
#include <stdlib.h>
struct Resource { int value; };
static int opens;
static int closes;
static int live;
// Construct a genuine native resource, with an explicit nullable result.
struct Resource *resource_open(int value) {
 if (value == -1) { return NULL; }
 struct Resource *resource = malloc(sizeof *resource);
 // Record successful ownership only after allocation and initialization.
 if (resource != NULL) { resource->value = value; ++opens; ++live; }
 return resource;
}
// Count each actual destructor and release precisely the original allocation.
void resource_close(struct Resource *resource) { ++closes; --live; free(resource); }
// Read the borrowed object and return the actual initialized caller-buffer alias.
wchar_t *read_alias(wchar_t *output, int count, struct Resource *resource) {
 if (count < 2) { return NULL; }
 output[0] = (wchar_t)resource->value;
 output[1] = 0;
 return output;
}
// Observe the still-live original object through its declared readonly loan.
int resource_value(struct Resource *resource) { return resource->value; }
// Observe only the initialized output retained independently of the resource.
int cursor_value(wchar_t *cursor) { return (int)cursor[0]; }
// Report successful native constructor calls.
int resource_opens(void) { return opens; }
// Report actual native destructor calls, including any erroneous duplicate.
int resource_closes(void) { return closes; }
// Report the remaining live native resources.
int resource_live(void) { return live; }
