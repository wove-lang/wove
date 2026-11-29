// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

struct fixture_size_holder { char payload[42]; };
extern struct fixture_size_holder fixture_size_object;
enum { fixture_size = __builtin_object_size(fixture_size_object.payload, 1) };
