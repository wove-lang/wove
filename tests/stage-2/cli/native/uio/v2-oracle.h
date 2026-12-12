/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_UIO_V2_ORACLE_H
#define WOVE_UIO_V2_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/uio.h>
#include <unistd.h>
/* Compare the complete original invalid count, offset, flags, result and errno. */
static inline bool fixture_preadv2_error(int fd, ssize_t observed, int observed_errno, int count, off_t offset, int flags) {
 errno = 0;
 ssize_t actual = preadv2(fd, NULL, count, offset, flags);
 return actual < 0 && observed == actual && observed_errno == errno && errno != 0;
}
/* Compare the complete original write error without substituting a legacy API. */
static inline bool fixture_pwritev2_error(int fd, ssize_t observed, int observed_errno, int count, off_t offset, int flags) {
 errno = 0;
 ssize_t actual = pwritev2(fd, NULL, count, offset, flags);
 return actual < 0 && observed == actual && observed_errno == errno && errno != 0;
}
/* Preserve the native zero-count read result with the original offset and flags. */
static inline bool fixture_preadv2_zero(int fd, ssize_t observed, int observed_errno, off_t offset, int flags) {
 errno = 0;
 ssize_t actual = preadv2(fd, NULL, 0, offset, flags);
 return observed == actual && (actual >= 0 || observed_errno == errno);
}
/* Preserve the native zero-count write result with the original offset and flags. */
static inline bool fixture_pwritev2_zero(int fd, ssize_t observed, int observed_errno, off_t offset, int flags) {
 errno = 0;
 ssize_t actual = pwritev2(fd, NULL, 0, offset, flags);
 return observed == actual && (actual >= 0 || observed_errno == errno);
}
/* Compare actual NOWAIT behavior and bytes against another native call on identically prepared resident data; unsupported filesystems retain their own result and errno. */
static inline bool fixture_preadv2_flags(int fd, ssize_t observed, int observed_errno, off_t offset, int flags, off_t before, unsigned char a, unsigned char b, unsigned char c, unsigned char d) {
 FILE *reference = tmpfile();
 /* A reference resource failure is a fixture failure, never an assumed API result. */
 if (reference == NULL) { return false; }
 int target = fileno(reference);
 unsigned char first[2] = {0, 0};
 unsigned char second[2] = {0, 0};
 struct iovec vectors[2] = {{first, sizeof first}, {second, sizeof second}};
 bool prepared = fwrite("abcdef", 1, 6, reference) == 6 && fflush(reference) == 0 && lseek(target, before, SEEK_SET) == before;
 errno = 0;
 ssize_t actual = prepared ? preadv2(target, vectors, 2, offset, flags) : -1;
 int error = errno;
 bool matches = prepared && observed == actual && (actual >= 0 || observed_errno == error) && lseek(fd, 0, SEEK_CUR) == lseek(target, 0, SEEK_CUR);
 /* Only successful native reads promise the observed bytes. Partial results compare the same initialized prefix and untouched fixture-owned suffix. */
 if (actual >= 0) { matches = matches && a == first[0] && b == first[1] && c == second[0] && d == second[1]; }
 return fclose(reference) == 0 && matches;
}
/* Compare actual APPEND behavior, file bytes and current position against the same original native call, without assuming that the filesystem accepts the flag. */
static inline bool fixture_pwritev2_flags(int fd, ssize_t observed, int observed_errno, off_t offset, int flags, off_t before) {
 FILE *reference = tmpfile();
 /* A reference resource failure remains a visible fixture failure. */
 if (reference == NULL) { return false; }
 int target = fileno(reference);
 unsigned char input[2] = {'a', 'b'};
 struct iovec vectors[2] = {{input, sizeof input}, {input + 1, 1}};
 bool prepared = fwrite("abbb", 1, 4, reference) == 4 && fflush(reference) == 0 && lseek(target, before, SEEK_SET) == before;
 errno = 0;
 ssize_t actual = prepared ? pwritev2(target, vectors, 2, offset, flags) : -1;
 int error = errno;
 unsigned char wanted[16] = {0};
 unsigned char found[16] = {0};
 ssize_t expected_size = pread(target, wanted, sizeof wanted, 0);
 ssize_t observed_size = pread(fd, found, sizeof found, 0);
 bool matches = prepared && observed == actual && (actual >= 0 || observed_errno == error) && expected_size >= 0 && observed_size == expected_size && memcmp(found, wanted, (size_t)expected_size) == 0 && lseek(fd, 0, SEEK_CUR) == lseek(target, 0, SEEK_CUR);
 return fclose(reference) == 0 && matches;
}
#endif
