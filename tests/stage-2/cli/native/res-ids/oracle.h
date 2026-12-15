// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdbool.h>
#include <unistd.h>
#include <errno.h>

static uid_t ur,ue,us;
static gid_t gr,ge,gs;
static int uid_status,uid_errno,gid_status,gid_errno;

// Capture all native identities independently, without changing credentials.
static inline void ids_prepare(void) { errno=EDOM;uid_status=getresuid(&ur,&ue,&us);uid_errno=errno;errno=EDOM;gid_status=getresgid(&gr,&ge,&gs);gid_errno=errno; }
// Seed this output differently from its separately observed native value.
static inline uid_t uid_real_seed(void) { return uid_status==0 ? (uid_t)(ur ^ 1u) : (uid_t)1; }
// Seed this output differently from its separately observed native value.
static inline uid_t uid_effective_seed(void) { return uid_status==0 ? (uid_t)(ue ^ 1u) : (uid_t)1; }
// Seed this output differently from its separately observed native value.
static inline uid_t uid_saved_seed(void) { return uid_status==0 ? (uid_t)(us ^ 1u) : (uid_t)1; }
// Compare the raw native status and errno without consuming failed output.
static inline bool uid_status_matches(int status,int error) { return status==uid_status && error==uid_errno; }
// Compare each successful native identity without assuming any two IDs are equal.
static inline bool uid_values_match(uid_t real,uid_t effective,uid_t saved) { return uid_status==0 && real==ur && effective==ue && saved==us; }
// Seed this output differently from its separately observed native value.
static inline gid_t gid_real_seed(void) { return gid_status==0 ? (gid_t)(gr ^ 1u) : (gid_t)1; }
// Seed this output differently from its separately observed native value.
static inline gid_t gid_effective_seed(void) { return gid_status==0 ? (gid_t)(ge ^ 1u) : (gid_t)1; }
// Seed this output differently from its separately observed native value.
static inline gid_t gid_saved_seed(void) { return gid_status==0 ? (gid_t)(gs ^ 1u) : (gid_t)1; }
// Compare the raw native status and errno without consuming failed output.
static inline bool gid_status_matches(int status,int error) { return status==gid_status && error==gid_errno; }
// Compare each successful native identity without assuming any two IDs are equal.
static inline bool gid_values_match(gid_t real,gid_t effective,gid_t saved) { return gid_status==0 && real==gr && effective==ge && saved==gs; }
