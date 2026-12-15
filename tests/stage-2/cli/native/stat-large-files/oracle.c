// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "oracle.h"
#if defined(WOVE_TEST_STAT)
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#if defined(WOVE_STAT_64)
typedef struct stat64 Status;
#define selected_stat stat64
#define selected_fstat fstat64
#define selected_lstat lstat64
#define selected_fstatat fstatat64
#else
typedef struct stat Status;
#define selected_stat stat
#define selected_fstat fstat
#define selected_lstat lstat
#define selected_fstatat fstatat
#endif
static bool root_owned, leaf_owned, link_owned;
static int file_fd=-1, directory_fd=-1;
static int expected_status, expected_errno;
static Status expected_info;

// Own a new private directory, sparse file and relative symbolic link without replacing existing paths.
bool status_setup(void) {
 if (mkdir("stat-large-fixture",0700)!=0) return false;
 root_owned=true;
 file_fd=open("stat-large-fixture/leaf",O_CREAT|O_EXCL|O_RDWR,0600);
 if (file_fd<0) return false;
 leaf_owned=true;
 const unsigned char bytes[]={65,66,67};
 if (write(file_fd,bytes,sizeof bytes)!=(ssize_t)sizeof bytes ||
  ftruncate(file_fd,((off_t)1<<33)+17)!=0) return false;
 directory_fd=open("stat-large-fixture",O_RDONLY|O_DIRECTORY);
 if (directory_fd<0 || symlink("leaf","stat-large-fixture/link")!=0) return false;
 link_owned=true;
 return true;
}

// Close both descriptors, prove they are closed and remove only names owned by this setup.
bool status_cleanup(void) {
 bool valid=root_owned;
 if (!root_owned) return false;
 if (file_fd>=0) {
  int fd=file_fd;file_fd=-1;
  if (close(fd)!=0) valid=false;
  errno=0;
  if (fcntl(fd,F_GETFD)!=-1 || errno!=EBADF) valid=false;
 }
 if (directory_fd>=0) {
  int fd=directory_fd;directory_fd=-1;
  if (close(fd)!=0) valid=false;
  errno=0;
  if (fcntl(fd,F_GETFD)!=-1 || errno!=EBADF) valid=false;
 }
 if (link_owned && unlink("stat-large-fixture/link")!=0) valid=false;
 if (leaf_owned && unlink("stat-large-fixture/leaf")!=0) valid=false;
 if (rmdir("stat-large-fixture")!=0) valid=false;
 root_owned=leaf_owned=link_owned=false;
 return valid;
}

// Supply the fixture's live file descriptor without transferring ownership.
int status_file(void) { return file_fd; }
// Supply the independently owned directory descriptor for relative path resolution.
int status_directory(void) { return directory_fd; }
// Observe the selected native stat call with the original caller path.
void status_prepare_stat(const char *path) {
 errno=EDOM;expected_status=selected_stat(path,&expected_info);expected_errno=errno;
}
// Observe the selected native fstat call with the original descriptor.
void status_prepare_fstat(int fd) {
 errno=EDOM;expected_status=selected_fstat(fd,&expected_info);expected_errno=errno;
}
// Observe the selected native lstat call without changing its final-component link behavior.
void status_prepare_lstat(const char *path) {
 errno=EDOM;expected_status=selected_lstat(path,&expected_info);expected_errno=errno;
}
// Observe the selected native fstatat call with all original directory, path and flag operands.
void status_prepare_fstatat(int fd,const char *path,int flags) {
 errno=EDOM;expected_status=selected_fstatat(fd,path,&expected_info,flags);expected_errno=errno;
}
// Compare raw return status and errno independently of any output storage.
bool status_matches(int result,int observed_errno) {
 return result==expected_status && observed_errno==expected_errno;
}
// Compare only native public fields of a successful result, never padding or failed output.
bool status_fields(uint64_t device,uint64_t inode,uint64_t mode,uint64_t links,
 uint64_t uid,uint64_t gid,uint64_t special,uint64_t size,uint64_t block_size,uint64_t blocks) {
 if (expected_status!=0) return false;
 return device==(uint64_t)expected_info.st_dev && inode==(uint64_t)expected_info.st_ino &&
  mode==(uint64_t)expected_info.st_mode && links==(uint64_t)expected_info.st_nlink &&
  uid==(uint64_t)expected_info.st_uid && gid==(uint64_t)expected_info.st_gid &&
  special==(uint64_t)expected_info.st_rdev && size==(uint64_t)expected_info.st_size &&
  block_size==(uint64_t)expected_info.st_blksize && blocks==(uint64_t)expected_info.st_blocks;
}
#endif
