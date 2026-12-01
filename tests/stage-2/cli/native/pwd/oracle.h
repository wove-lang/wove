// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <pwd.h>
#include <stdint.h>
#include <stddef.h>

#include <unistd.h>
// Inspect the modeled fields using the SDK's complete native record layout.
static inline _Bool fixture_record(const struct passwd *entry) { return entry->pw_uid == (uid_t)17 && entry->pw_gid == (gid_t)23; }
// Select an existing user without embedding a platform account name.
static inline uid_t fixture_uid(void) { return getuid(); }
// Compare the scalar lookup result with an independent native database lookup.
static inline _Bool fixture_ids(uid_t uid, gid_t gid) { struct passwd *entry = getpwuid(getuid()); return entry && entry->pw_uid == uid && entry->pw_gid == gid; }
