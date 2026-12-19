// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_SCALAR_BORROW_CALLBACK_H
#define WOVE_SCALAR_BORROW_CALLBACK_H
#include <stdint.h>
int32_t borrow_invoke(int32_t (*callback)(const int *, const int *, int32_t), int32_t depth);
int32_t borrow_exercise(int32_t (*callback)(const int *, const int *, int32_t), void (*notify)(const int *));
int32_t borrow_nullable(int32_t (*callback)(const int *, const int *, int32_t));
int32_t borrow_null_pointee(int32_t (*callback)(const int *, const int *, int32_t));
int32_t borrow_read(const int *value);
void borrow_record(int32_t value);
int32_t borrow_mixed(double (*callback)(const int *, const double *, int32_t));
int32_t borrow_real(double (*callback)(const double *));
double borrow_real_read(const double *value);
struct scored { int32_t points; };
int32_t borrow_slots(int32_t (*callback)(const struct scored **, const struct scored **), int32_t mode);
#endif
