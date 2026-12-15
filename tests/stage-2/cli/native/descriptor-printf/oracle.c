/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "oracle.h"
#if defined(WOVE_TEST_DESCRIPTOR_PRINTF)
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static int descriptors[2] = {-1, -1};
static int expected_result, expected_errno;

/* Save integers only; the two Wove File owners retain all close responsibilities. */
void descriptor_printf_remember(FILE *actual, FILE *reference) {
 descriptors[0] = fileno(actual);
 descriptors[1] = fileno(reference);
}

/* Observe both lexical owners before any later allocation could reuse their descriptors. */
bool descriptor_printf_closed(void) {
 int saved = errno;
 bool closed = true;
 /* Each remembered descriptor came from a distinct private temporary file. */
 for (unsigned index = 0; index < 2; ++index) {
  errno = 0;
  if (descriptors[index] < 0 || fcntl(descriptors[index], F_GETFD) != -1 || errno != EBADF) closed = false;
 }
 errno = saved;
 return closed;
}

/* Exercise an original native call with no variadic operands and a literal percent escape. */
void descriptor_printf_plain(FILE *reference) {
 errno = EDOM;
 expected_result = dprintf(fileno(reference), "plain %%\n");
 expected_errno = errno;
}

/* Let C perform its own small-integer and float promotions, including a binary NUL output byte. */
void descriptor_printf_promoted(FILE *reference) {
 errno = EDOM;
 expected_result = dprintf(fileno(reference), "%d:%d:%d:%d:%.2f:%.2f:%u:%c:%%\n",
  (int8_t)-7, (uint8_t)250, (int16_t)-300, (uint16_t)60000,
  (float)1.25, (double)2.5, (uint32_t)4000000000U, (int)0);
 expected_errno = errno;
}

/* Preserve the caller-selected invalid descriptor in an independent actual native error call. */
void descriptor_printf_invalid(int descriptor) {
 errno = EDOM;
 expected_result = dprintf(descriptor, "plain %%\n");
 expected_errno = errno;
}

/* Invalid-descriptor coverage must reach the native EBADF boundary, not an arbitrary failure. */
bool descriptor_printf_error(void) { return expected_result < 0 && expected_errno == EBADF; }

/* Compare full binary output without seeking, flushing or changing either descriptor's offset. */
static bool same_output(FILE *actual, FILE *reference) {
 int actual_fd = fileno(actual), reference_fd = fileno(reference);
 struct stat first, second;
 if (actual_fd != descriptors[0] || reference_fd != descriptors[1]) return false;
 if (fcntl(actual_fd, F_GETFD) == -1 || fcntl(reference_fd, F_GETFD) == -1) return false;
 if (fstat(actual_fd, &first) != 0 || fstat(reference_fd, &second) != 0) return false;
 if (first.st_size != second.st_size || first.st_size < 0 || first.st_size > 256) return false;
 unsigned char bytes[256], expected[256];
 ssize_t actual_count = pread(actual_fd, bytes, sizeof bytes, 0);
 ssize_t reference_count = pread(reference_fd, expected, sizeof expected, 0);
 return actual_count == first.st_size && reference_count == second.st_size &&
  memcmp(bytes, expected, (size_t)actual_count) == 0;
}

/* Keep raw per-call return count/errno and accumulated native bytes, with both descriptors still reusable. */
bool descriptor_printf_observe(FILE *actual, FILE *reference, int result, int observed_errno) {
 return result == expected_result && observed_errno == expected_errno && same_output(actual, reference);
}
#endif
