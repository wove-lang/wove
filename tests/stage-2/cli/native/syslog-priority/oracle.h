/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <syslog.h>

/* Read each native constant independently of the bundled Wove declaration. */
static inline int fixture_primask(void) { return LOG_PRIMASK; }
/* Preserve the selected platform's facility bits. */
static inline int fixture_facmask(void) { return LOG_FACMASK; }
/* Darwin and glibc need not publish the same facility count. */
static inline int fixture_nfacilities(void) { return LOG_NFACILITIES; }
/* Compare the selected header's exact priority extraction. */
static inline int fixture_priority(int value) { return LOG_PRI(value); }
/* Compare the native facility-number convention, without reconstructing the macro. */
static inline int fixture_facility(int value) { return LOG_FAC(value); }
/* Compare native composition, without assuming shifts or bit positions. */
static inline int fixture_compose(int facility, int priority) { return LOG_MAKEPRI(facility, priority); }
