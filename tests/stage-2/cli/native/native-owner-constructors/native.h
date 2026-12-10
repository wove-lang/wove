// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <wchar.h>
struct Resource;
struct Resource *resource_open(int value);
void resource_close(struct Resource *resource);
wchar_t *read_alias(wchar_t *output, int count, struct Resource *resource);
int resource_value(struct Resource *resource);
int cursor_value(wchar_t *cursor);
int resource_opens(void);
int resource_closes(void);
int resource_live(void);
