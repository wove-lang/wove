/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_RENAME_ORACLE_H
#define WOVE_RENAME_ORACLE_H
#include <stdbool.h>
#include <stdint.h>
typedef struct rename_fixture rename_fixture;
rename_fixture *rename_empty(void);
rename_fixture *rename_conflict(void);
void rename_drop(rename_fixture *context);
int rename_old_directory(const rename_fixture *context);
int rename_new_directory(const rename_fixture *context);
bool rename_prepare(rename_fixture *context, unsigned int flags);
bool rename_observe(const rename_fixture *context, int actual, int actual_errno);
bool rename_rejected_existing(const rename_fixture *context);
bool rename_succeeded(const rename_fixture *context);
bool rename_clean(void);
unsigned int fixture_RENAME_NOREPLACE(void);
unsigned int fixture_RENAME_EXCHANGE(void);
unsigned int fixture_RENAME_WHITEOUT(void);
unsigned int fixture_RENAME_EXCL(void);
unsigned int fixture_RENAME_SWAP(void);
unsigned int fixture_RENAME_SECLUDE(void);
unsigned int fixture_RENAME_NOFOLLOW_ANY(void);
unsigned int fixture_RENAME_RESOLVE_BENEATH(void);

#endif
