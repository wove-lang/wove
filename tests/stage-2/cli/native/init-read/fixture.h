// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_INIT_READ_FIXTURE_H
#define WOVE_INIT_READ_FIXTURE_H
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
typedef struct { int32_t error; uint32_t payload; bool live; } fixture_report;
static const fixture_report *fixture_last_address;
static uint32_t fixture_drop_count_value, fixture_bad_drop_count_value, fixture_init_calls_value;
// Reset fixture observations before any owner is allocated.
static inline void fixture_reset(void) {
    fixture_last_address = NULL;
    fixture_drop_count_value = fixture_bad_drop_count_value = fixture_init_calls_value = 0;
}
// Complete a real initializer with independent payload, native return and owner liveness.
static inline int32_t fixture_try_init(fixture_report *report, bool succeed) {
    ++fixture_init_calls_value;
    fixture_last_address = report;
    report->live = succeed;
    report->error = succeed ? 0 : -45;
    report->payload = 73;
    return succeed ? 0 : 7;
}
// Use a nonzero activation status and a zero failure to test declared status normalization.
static inline int32_t fixture_status_init(fixture_report *report, bool succeed) {
    (void)fixture_try_init(report, succeed);
    report->error = succeed ? 0 : -31;
    return succeed ? 3 : 0;
}
// Every completed return owns a valid destructible object under this distinct native contract.
static inline int32_t fixture_always_init(fixture_report *report) {
    (void)fixture_try_init(report, true);
    report->error = 7;
    return 7;
}
// Observe initialized diagnostic bytes and the exact address even when initialization failed.
static inline int32_t fixture_error(const fixture_report *report) {
    if (report == NULL) { return 73; }
    return report == fixture_last_address && report->payload == 73 ? report->error : -999;
}
// An independent nullable reader exercises the opposite metadata order.
static inline int32_t fixture_error_reverse(const fixture_report *report) { return fixture_error(report); }
// Ordinary active operations retain their original contract.
static inline uint32_t fixture_read(const fixture_report *report) { return report->live ? report->payload : 999; }
// An exclusive operation is used by the real overlap rejection control.
static inline void fixture_write(fixture_report *report, int32_t observed) { report->error = observed; }
// The destructor counts invalid failure cleanup separately from valid owned release.
static inline void fixture_drop(fixture_report *report) {
    if (!report->live) { ++fixture_bad_drop_count_value; }
    else { ++fixture_drop_count_value; report->live = false; }
}
// Cleanup counters are observable native effects rather than emitted-text assertions.
static inline uint32_t fixture_drops(void) { return fixture_drop_count_value; }
// Invalid destructor calls must remain absent.
static inline uint32_t fixture_bad_drops(void) { return fixture_bad_drop_count_value; }
// Initializer expressions must execute exactly once.
static inline uint32_t fixture_init_calls(void) { return fixture_init_calls_value; }
// Reject accidental entry before any native attempt without dereferencing uninitialized bytes.
static inline int32_t fixture_forbidden(const fixture_report *report) {
    // A native attempt records this exact address before publishing diagnostic bytes.
    if (report != fixture_last_address) {
        fputs("unexpected native diagnostic call\n", stderr);
        return 99;
    }
    return fixture_error(report);
}
#endif
