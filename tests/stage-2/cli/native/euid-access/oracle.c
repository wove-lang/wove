// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "oracle.h"
#if defined(WOVE_TEST_EFFECTIVE_ACCESS)
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#if defined(WOVE_EFFECTIVE_EUID)
#define selected_access euidaccess
#elif defined(WOVE_EFFECTIVE_EACCESS)
#define selected_access eaccess
#else
#define selected_access access
#endif
static bool root_owned, file_owned;
static int expected_result, expected_errno;

// Create a private directory and file exclusively without inferring which permissions the caller has.
bool effective_setup(void) {
 if (mkdir("effective-access-fixture",0700)!=0) return false;
 root_owned=true;
 int fd=open("effective-access-fixture/leaf",O_CREAT|O_EXCL|O_WRONLY,0600);
 if (fd<0) return false;
 file_owned=true;
 return close(fd)==0;
}

// Remove only the file and directory successfully created by this fixture.
bool effective_cleanup(void) {
 if (!root_owned) return false;
 bool valid=true;
 if (file_owned && unlink("effective-access-fixture/leaf")!=0) valid=false;
 if (rmdir("effective-access-fixture")!=0) valid=false;
 root_owned=file_owned=false;
 return valid;
}

// Ask the selected actual native function about the same path and mode as the Wove call.
void effective_prepare(const char *path,int mode) {
 errno=EDOM;
 expected_result=selected_access(path,mode);
 expected_errno=errno;
}

// Preserve native success or failure and errno without assumptions about uid, capabilities or mode bits.
bool effective_matches(int result,int observed_errno) {
 return result==expected_result && observed_errno==expected_errno;
}
#endif
