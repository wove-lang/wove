/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_SEED_FIELD_MOVE_FIXTURE_H
#define WOVE_SEED_FIELD_MOVE_FIXTURE_H
#include <stdbool.h>
#include <stdint.h>
void fixture_source(int32_t group, const uint8_t program[5], const uint8_t arguments[7],
                    const uint8_t output[42], const uint8_t trace[9], uint32_t error, bool cleanup_error);
void fixture_capture(int32_t group, const uint8_t output[42], const uint8_t trace[9], bool siblings_live, uint32_t error);
#endif
