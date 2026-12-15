/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "oracle.h"
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

struct duplicate_context {
 int descriptors[8];
 int reference_result;
 int reference_errno;
 int reference_target;
 int reference_flags;
};
static unsigned live_contexts;
static unsigned cleanup_errors;

/* Close only descriptors created by this fixture, including partially created contexts. */
void duplicate_drop(duplicate_context *context) {
 int saved_errno = errno;
 if (context == NULL) return;
 /* Each slot owns a distinct descriptor number even after target replacement. */
 for (unsigned index = 0; index < 8; ++index) {
  if (context->descriptors[index] >= 0 && close(context->descriptors[index]) != 0) ++cleanup_errors;
 }
 free(context);
 --live_contexts;
 errno = saved_errno;
}

/* Allocate separate actual/reference pipe pairs without using any inherited descriptor. */
duplicate_context *duplicate_new(void) {
 duplicate_context *context = calloc(1, sizeof(*context));
 if (context == NULL) return NULL;
 ++live_contexts;
 for (unsigned index = 0; index < 8; ++index) context->descriptors[index] = -1;
 /* Nonblocking reads turn a wrong duplicate into a failure instead of a hang. */
 for (unsigned index = 0; index < 8; index += 2) {
  if (pipe(&context->descriptors[index]) != 0) { duplicate_drop(context); return NULL; }
  /* Start with CLOEXEC set so flags zero must clear it on a distinct target. */
  for (unsigned offset = 0; offset < 2; ++offset) {
   int fd = context->descriptors[index + offset];
   /* Roll back the complete owned prefix if either descriptor setup fails. */
   if (fcntl(fd, F_SETFD, FD_CLOEXEC) != 0 || fcntl(fd, F_SETFL, O_NONBLOCK) != 0) {
    duplicate_drop(context); return NULL;
   }
  }
 }
 return context;
}

/* Return the real fixture-owned source descriptor as a full native int. */
int duplicate_source(const duplicate_context *context) { return context->descriptors[0]; }

/* Return an already-open fixture-owned target that the native operation replaces. */
int duplicate_target(const duplicate_context *context) { return context->descriptors[2]; }

/* Map only the two actual caller targets to the corresponding independent reference pair. */
static int reference_target(const duplicate_context *context, int target) {
 if (target == context->descriptors[0]) return context->descriptors[4];
 if (target == context->descriptors[2]) return context->descriptors[6];
 return -1;
}

/* Record actual native return, errno and target flags without imposing a replacement policy. */
static bool record_reference(duplicate_context *context, int target, int result, int observed_errno) {
 context->reference_result = result;
 context->reference_errno = observed_errno;
 context->reference_target = target;
 context->reference_flags = fcntl(target, F_GETFD);
 return context->reference_flags >= 0 && (result == -1 || result == target);
}

/* Use the actual dup2 operation as the independent baseline, including its same-fd behavior. */
bool duplicate2_prepare(duplicate_context *context, int target) {
 int mapped = reference_target(context, target);
 if (mapped < 0) return false;
 errno = EDOM;
 int result = dup2(context->descriptors[4], mapped);
 int observed_errno = errno;
 return record_reference(context, mapped, result, observed_errno);
}

#if defined(WOVE_DUP3_REFERENCE)
/* Compile the actual dup3 reference only in contexts declaring the tested native operation. */
bool duplicate3_prepare(duplicate_context *context, int target, int flags) {
 int mapped = reference_target(context, target);
 if (mapped < 0) return false;
 errno = EDOM;
 int result = dup3(context->descriptors[4], mapped, flags);
 int observed_errno = errno;
 return record_reference(context, mapped, result, observed_errno);
}
#endif

/* Exercise the original pipe description; both ends belong to this isolated context. */
static bool transfer(int writer, int reader) {
 const unsigned char expected = 0xA7;
 unsigned char actual = 0;
 return write(writer, &expected, 1) == 1 && read(reader, &actual, 1) == 1 && actual == expected;
}

/* Compare the complete native result/error/flags and observe preserved or replaced descriptions. */
bool duplicate_observe(duplicate_context *context, int target, int actual, int actual_errno) {
 /* Retain native error details and both descriptors' independent flag state. */
 if (fcntl(context->descriptors[0], F_GETFD) != fcntl(context->descriptors[4], F_GETFD)) return false;
 if (actual_errno != context->reference_errno ||
  actual != (context->reference_result < 0 ? -1 : target) ||
  fcntl(target, F_GETFD) != context->reference_flags) return false;
 /* Neither success nor rejection may damage the original source pipe. */
 if (!transfer(context->descriptors[1], context->descriptors[0]) ||
  !transfer(context->descriptors[5], context->descriptors[4])) return false;
 /* Successful replacement shares the source description; rejection retains the old target. */
 if (context->reference_result >= 0) {
  return transfer(context->descriptors[1], target) &&
   transfer(context->descriptors[5], context->reference_target);
 }
 if (target == context->descriptors[0]) return true;
 return transfer(context->descriptors[3], target) &&
  transfer(context->descriptors[7], context->reference_target);
}

/* Require every owned context and descriptor to be released, including Wove early returns. */
bool duplicate_clean(void) { return live_contexts == 0 && cleanup_errors == 0; }
