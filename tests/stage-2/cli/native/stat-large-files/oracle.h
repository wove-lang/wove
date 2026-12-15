// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdbool.h>
#include <stdint.h>
#include <sys/stat.h>
bool status_setup(void);
bool status_cleanup(void);
int status_file(void);
int status_directory(void);
void status_prepare_stat(const char *path);
void status_prepare_fstat(int fd);
void status_prepare_lstat(const char *path);
void status_prepare_fstatat(int fd, const char *path, int flags);
bool status_matches(int result, int observed_errno);
bool status_fields(uint64_t device,uint64_t inode,uint64_t mode,uint64_t links,
 uint64_t uid,uint64_t gid,uint64_t special,uint64_t size,uint64_t block_size,uint64_t blocks);
