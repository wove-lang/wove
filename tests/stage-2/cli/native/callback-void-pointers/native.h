// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_CALLBACK_VOID_POINTERS_H
#define WOVE_CALLBACK_VOID_POINTERS_H
int callback_read(const int *value);
double callback_real_read(const double *value);
int callback_erased(int (*receive)(const void *, const void *), int depth);
int callback_typed(int (*receive)(const int *, const int *), int depth);
int callback_mixed(int (*receive)(const void *, const int *), int depth);
int callback_probe(int (*erased)(const void *, const void *), int (*typed)(const int *, const int *), int (*mixed)(const void *, const int *));
int callback_null(int (*receive)(const void *, const void *));
int callback_real(double (*receive)(const void *));
#endif
