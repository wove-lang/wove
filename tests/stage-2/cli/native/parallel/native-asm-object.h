// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_PARALLEL_NATIVE_ASM_OBJECT_H
#define WOVE_PARALLEL_NATIVE_ASM_OBJECT_H

typedef struct fixture_object_data *fixture_handle;

#if defined(__APPLE__)
#if defined(WOVE_FIXTURE_CHANGED_ASM_OBJECT)
extern fixture_handle fixture_object __asm__("_fixture_changed_object");
#elif defined(WOVE_FIXTURE_DEFINED_ASM_OBJECT)
fixture_handle fixture_object __asm__("_fixture_linked_object") = 0;
#else
extern fixture_handle fixture_object __asm__("_fixture_linked_object");
#endif
#else
#if defined(WOVE_FIXTURE_CHANGED_ASM_OBJECT)
extern fixture_handle fixture_object __asm__("fixture_changed_object");
#elif defined(WOVE_FIXTURE_DEFINED_ASM_OBJECT)
fixture_handle fixture_object __asm__("fixture_linked_object") = 0;
#else
extern fixture_handle fixture_object __asm__("fixture_linked_object");
#endif
#endif

int fixture_read_object(fixture_handle object);
int fixture_release_object(fixture_handle object);

#endif
