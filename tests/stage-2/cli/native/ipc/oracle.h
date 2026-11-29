// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_TEST_IPC_ORACLE_H
#define WOVE_TEST_IPC_ORACLE_H

#include <stdbool.h>
#include <stdio.h>
#include <sys/ipc.h>

_Static_assert(_Generic(&ftok, key_t (*)(const char *, int): 1, default: 0), "ftok prototype");

static inline bool fixture_create_file(const char *path)
{
	FILE *file = fopen(path, "wb");
	return file != NULL && fclose(file) == 0;
}

static inline bool fixture_ipc_key(const char *path, int id, key_t value)
{
	return value != (key_t)-1 && value == ftok(path, id);
}

static inline bool fixture_missing_key(key_t value)
{
	return value == (key_t)-1;
}

static inline bool fixture_ipc_values(int create, int exclusive, int nowait, key_t private_key,
	int remove_op, int set_op, int stat_op)
{
	return create == IPC_CREAT && exclusive == IPC_EXCL && nowait == IPC_NOWAIT
		&& private_key == IPC_PRIVATE && remove_op == IPC_RMID && set_op == IPC_SET
		&& stat_op == IPC_STAT;
}

static inline bool fixture_ipc_permissions(const struct ipc_perm *value)
{
	return value->uid == (uid_t)12 && value->gid == (gid_t)34
		&& value->cuid == (uid_t)56 && value->cgid == (gid_t)78
		&& value->mode == (mode_t)0600;
}

#endif
