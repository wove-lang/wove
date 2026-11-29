// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#pragma pack(push, 1)
struct native { int value; };
#pragma pack(pop)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused"
#pragma clang diagnostic pop
#pragma clang assume_nonnull begin
#pragma clang assume_nonnull end
int main(void) { return 42; }
