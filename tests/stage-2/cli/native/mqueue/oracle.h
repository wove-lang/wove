// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <mqueue.h>
#include <stdint.h>
#include <stddef.h>

#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
static char fixture_queue_name[64];
// Prepare a process-local name before opening any fixture resource.
static inline const char *fixture_name(void) { snprintf(fixture_queue_name, sizeof fixture_queue_name, "/wove-mq-%ld", (long)getpid()); return fixture_queue_name; }
// Create only the fixture resource; Wove performs every declared query and cleanup call.
static inline mqd_t fixture_open(void) { struct mq_attr attributes = {0}; attributes.mq_maxmsg = 2; attributes.mq_msgsize = 8; return mq_open(fixture_queue_name, O_CREAT | O_EXCL | O_RDWR, 0600, &attributes); }
// Test the native descriptor failure sentinel without choosing its Wove representation.
static inline _Bool fixture_valid(mqd_t queue) { return queue != (mqd_t)-1; }
// Check every standard output field from the real queue's attribute query.
static inline _Bool fixture_attributes(const struct mq_attr *attributes) { return attributes->mq_flags == 0 && attributes->mq_maxmsg == 2 && attributes->mq_msgsize == 8 && attributes->mq_curmsgs == 0; }
