/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "oracle.h"
#if defined(WOVE_TEST_UNISTD_LARGE)
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#if defined(WOVE_UNISTD_64)
#define selected_pread pread64
#define selected_pwrite pwrite64
#define selected_lseek lseek64
#define selected_ftruncate ftruncate64
#define selected_truncate truncate64
#else
#define selected_pread pread
#define selected_pwrite pwrite
#define selected_lseek lseek
#define selected_ftruncate ftruncate
#define selected_truncate truncate
#endif
static bool root_owned;
static int actual = -1, reference = -1;
static ssize_t expected_io;
static int expected_status, expected_errno;
static LargeOffset expected_offset;
static unsigned char expected_bytes[4];

/* Acquire only newly created private fixture paths, with no overwrite of existing files. */
bool large_setup(void) {
 if (mkdir("unistd-large-fixture", 0700) != 0) return false;
 root_owned = true;
 actual = open("unistd-large-fixture/actual", O_CREAT | O_EXCL | O_RDWR, 0600);
 reference = open("unistd-large-fixture/reference", O_CREAT | O_EXCL | O_RDWR, 0600);
 if (actual < 0 || reference < 0) return false;
 const unsigned char seed[] = {65,66,67};
 return write(actual,seed,3)==3 && write(reference,seed,3)==3 &&
  selected_lseek(actual,1,SEEK_SET)==1 && selected_lseek(reference,1,SEEK_SET)==1;
}

/* Close acquired descriptors and remove only names below the directory this fixture created. */
bool large_cleanup(void) {
 bool valid = true;
 if (!root_owned) return false;
 if (actual >= 0 && close(actual) != 0) valid = false;
 if (reference >= 0 && close(reference) != 0) valid = false;
 actual = reference = -1;
 if (unlink("unistd-large-fixture/actual") != 0 && errno != ENOENT) valid = false;
 if (unlink("unistd-large-fixture/reference") != 0 && errno != ENOENT) valid = false;
 if (rmdir("unistd-large-fixture") != 0) valid = false;
 root_owned = false;
 return valid;
}

/* Supply the existing descriptor without transferring its fixture-owned cleanup obligation. */
int large_actual(void) { return actual; }
/* Clear the entire output capacity before each native comparison. */
void large_clear(unsigned char *data) { memset(data,0,4); }
/* Supply one explicit write byte without a text or terminator convention. */
void large_seed(unsigned char *data) { memset(data,0,4);data[0]=68; }
/* Preserve the native size_t argument identity. */
size_t large_count(unsigned value) { return (size_t)value; }
/* Supply a genuine native offset without a Wove builtin alias. */
LargeOffset large_zero(void) { return 0; }
/* Select the second byte for the short positioned read. */
LargeOffset large_one(void) { return 1; }
/* Keep the write immediately after the seeded bytes. */
LargeOffset large_three(void) { return 3; }
/* Shrink only the private fixture files to two bytes. */
LargeOffset large_two(void) { return 2; }
/* Exercise a position beyond both signed and unsigned 32-bit offsets. */
LargeOffset large_wide(void) { return ((LargeOffset)1 << 33) + 17; }
/* Exercise native negative-offset and negative-length failures. */
LargeOffset large_negative(void) { return -1; }
/* Assert a concrete short count or error without changing the native result type. */
bool large_count_is(ssize_t value,int expected) { return value == expected; }

/* Compare cursor state independently of the positioned transfer result. */
static bool cursors_match(void) {
 return selected_lseek(actual,0,SEEK_CUR)==selected_lseek(reference,0,SEEK_CUR);
}

/* Compare exact private-file sizes and at most eight content bytes, even after sparse extension. */
static bool files_match(void) {
 struct stat left,right;
 if (fstat(actual,&left)!=0 || fstat(reference,&right)!=0 || left.st_size!=right.st_size) return false;
 unsigned char a[8]={0},b[8]={0};
 ssize_t an=selected_pread(actual,a,sizeof a,0),bn=selected_pread(reference,b,sizeof b,0);
 return an==bn && an>=0 && memcmp(a,b,(size_t)an)==0;
}

/* Observe the ordinary or explicit-large native reference read on independent storage. */
void large_prepare_read(int fd,size_t count,LargeOffset offset) {
 memset(expected_bytes,0,sizeof expected_bytes);
 errno=EDOM;
 expected_io=selected_pread(fd<0 ? fd : reference,expected_bytes,count,offset);
 expected_errno=errno;
}

/* Retain raw short/error counts, errno, all output bytes and unchanged descriptor cursor. */
bool large_read_matches(const unsigned char *data,ssize_t result,int observed_errno) {
 return result==expected_io && observed_errno==expected_errno &&
  memcmp(data,expected_bytes,sizeof expected_bytes)==0 && cursors_match();
}

/* Apply the same caller bytes and offset to the independent native write reference. */
void large_prepare_write(int fd,const unsigned char *data,size_t count,LargeOffset offset) {
 errno=EDOM;
 expected_io=selected_pwrite(fd<0 ? fd : reference,data,count,offset);
 expected_errno=errno;
}

/* Preserve the native write result and cursor while checking private-file content. */
bool large_write_matches(ssize_t result,int observed_errno) {
 return result==expected_io && observed_errno==expected_errno && cursors_match() && files_match();
}

/* Preserve the full native result for the caller's exact origin and offset. */
void large_prepare_seek(int fd,LargeOffset offset,int origin) {
 errno=EDOM;
 expected_offset=selected_lseek(fd<0 ? fd : reference,offset,origin);
 expected_errno=errno;
}

/* Check complete offset identity without narrowing to an assumed builtin width. */
bool large_seek_matches(LargeOffset result,int observed_errno) {
 return result==expected_offset && observed_errno==expected_errno && cursors_match();
}

/* Confirm seeking beyond 32 bits has not written or extended either private file. */
bool large_files_small(void) {
 struct stat left,right;
 return fstat(actual,&left)==0 && fstat(reference,&right)==0 && left.st_size==4 && right.st_size==4;
}

/* Apply descriptor truncation to the independent fixture file and save its raw native result. */
void large_prepare_ftruncate(int fd,LargeOffset length) {
 errno=EDOM;
 expected_status=selected_ftruncate(fd<0 ? fd : reference,length);
 expected_errno=errno;
}

/* Apply path truncation only below the fixture-owned directory. */
void large_prepare_truncate(LargeOffset length) {
 errno=EDOM;
 expected_status=selected_truncate("unistd-large-fixture/reference",length);
 expected_errno=errno;
}

/* Require a private missing filename to fail without creating or replacing it. */
void large_prepare_missing(LargeOffset length) {
 errno=EDOM;
 expected_status=selected_truncate("unistd-large-fixture/missing",length);
 expected_errno=errno;
}

/* Compare raw status, errno, retained cursor and bounded content after success or failure. */
bool large_status_matches(int result,int observed_errno) {
 return result==expected_status && observed_errno==expected_errno && cursors_match() && files_match();
}
#endif
