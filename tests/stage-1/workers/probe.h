// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_SEED_WORKER_PROBE_H
#define WOVE_SEED_WORKER_PROBE_H

#include <stdbool.h>
#include <stdint.h>

void begin_probe(void);
void reject_submission(void);
bool on_worker(void);
uint32_t created(void);
bool finish_probe(bool wide);

#endif
