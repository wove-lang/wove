/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "oracle.h"
#if defined(WOVE_TEST_UIO_LARGE)
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <unistd.h>
#if defined(WOVE_UIO_64)
#define selected_seek lseek64
#define selected_pread pread64
#define selected_fstat fstat64
#define selected_stat stat64
#if defined(WOVE_UIO_V2)
#define selected_read preadv64v2
#define selected_write pwritev64v2
#else
#define selected_read preadv64
#define selected_write pwritev64
#endif
#else
#define selected_seek lseek
#define selected_pread pread
#define selected_fstat fstat
#define selected_stat stat
#if defined(WOVE_UIO_V2)
#define selected_read preadv2
#define selected_write pwritev2
#else
#define selected_read preadv
#define selected_write pwritev
#endif
#endif
static int descriptors[2]={-1,-1};
static ssize_t expected_result;
static int expected_errno;
static unsigned char expected_first[3],expected_second[3];
static unsigned char input[2]={97,98};

/* Prepare two real private streams with identical bytes and current positions. */
bool uio_initialize(FILE *actual,FILE *reference) {
 const unsigned char seed[6]={97,98,99,100,101,102};
 return fwrite(seed,1,6,actual)==6 && fflush(actual)==0 &&
  fwrite(seed,1,6,reference)==6 && fflush(reference)==0 &&
  selected_seek(fileno(actual),0,SEEK_SET)==0 && selected_seek(fileno(reference),0,SEEK_SET)==0;
}

/* Retain descriptor integers only; canonical File ownership stays with Wove. */
void uio_remember(FILE *actual,FILE *reference) {
 descriptors[0]=fileno(actual);descriptors[1]=fileno(reference);
}

/* Observe owner cleanup before any subsequent allocation can reuse a descriptor. */
bool uio_dropped(void) {
 int saved=errno;
 bool valid=true;
 /* Both remembered descriptors belonged to live fixture-owned File values. */
 for (unsigned index=0;index<2;++index) {
  errno=0;
  if (descriptors[index]<0 || fcntl(descriptors[index],F_GETFD)!=-1 || errno!=EBADF) valid=false;
 }
 errno=saved;
 return valid;
}

/* Preserve the selected original native offset type. */
UioOffset uio_zero(void) { return 0; }
/* Select the second source byte without changing descriptor cursor. */
UioOffset uio_one(void) { return 1; }
/* State the concrete three-byte gather cursor advancement. */
UioOffset uio_three(void) { return 3; }
/* State the concrete four-byte scatter cursor advancement and EOF prefix. */
UioOffset uio_four(void) { return 4; }
/* Exercise a full native offset beyond unsigned 32-bit range with only three bytes. */
UioOffset uio_wide(void) { return ((UioOffset)1<<33)+17; }
/* Supply the v2 native current-position sentinel unchanged. */
UioOffset uio_current(void) { return -1; }
/* Use an invalid native offset distinct from v2 current-position semantics. */
UioOffset uio_negative(void) { return -2; }

/* Initialize complete private backing, including sentinel bytes outside both vector extents. */
void uio_clear(unsigned char *first,unsigned char *second) {
 memset(first,0,3);memset(second,0,3);first[0]=99;second[2]=77;
}

/* Call the actual native read variant using independent original vector backing. */
void uio_read_reference(FILE *reference,int fd,int count,UioOffset offset,int flags) {
 uio_clear(expected_first,expected_second);
 struct iovec vectors[2]={{expected_first+1,2},{expected_second,2}};
 const struct iovec *selected=count>0 && count<=2 ? vectors : NULL;
 errno=EDOM;
#if defined(WOVE_UIO_V2)
 expected_result=selected_read(fd<0 ? fd : fileno(reference),selected,count,offset,flags);
#else
 (void)flags;
 expected_result=selected_read(fd<0 ? fd : fileno(reference),selected,count,offset);
#endif
 expected_errno=errno;
}

/* Compare native count/errno/cursor and successful output, retaining untouched sentinel bytes. */
bool uio_read_matches(FILE *actual,FILE *reference,const unsigned char *first,const unsigned char *second,ssize_t result,int error) {
 return result==expected_result && error==expected_errno &&
  selected_seek(fileno(actual),0,SEEK_CUR)==selected_seek(fileno(reference),0,SEEK_CUR) &&
  (result<0 || (memcmp(first,expected_first,3)==0 && memcmp(second,expected_second,3)==0));
}

/* Perform the independent native gather with both shared occurrences of the same original input. */
void uio_write_reference(FILE *reference,int fd,int count,UioOffset offset,int flags) {
 struct iovec vectors[2]={{input,2},{input+1,1}};
 const struct iovec *selected=count>0 && count<=2 ? vectors : NULL;
 errno=EDOM;
#if defined(WOVE_UIO_V2)
 expected_result=selected_write(fd<0 ? fd : fileno(reference),selected,count,offset,flags);
#else
 (void)flags;
 expected_result=selected_write(fd<0 ? fd : fileno(reference),selected,count,offset);
#endif
 expected_errno=errno;
}

/* Compare bounded native file observations even after sparse extension beyond 32 bits. */
static bool files_match(int actual,int reference) {
 struct selected_stat left,right;
 if (selected_fstat(actual,&left)!=0 || selected_fstat(reference,&right)!=0 || left.st_size!=right.st_size) return false;
 unsigned char a[8]={0},b[8]={0};
 ssize_t an=selected_pread(actual,a,sizeof a,0),bn=selected_pread(reference,b,sizeof b,0);
 if (an<0 || an!=bn || memcmp(a,b,(size_t)an)!=0) return false;
 an=selected_pread(actual,a,sizeof a,uio_wide());bn=selected_pread(reference,b,sizeof b,uio_wide());
 return an>=0 && an==bn && memcmp(a,b,(size_t)an)==0;
}

/* Retain the complete native gather result, errno, cursor and both low/high content ranges. */
bool uio_write_matches(FILE *actual,FILE *reference,ssize_t result,int error) {
 return result==expected_result && error==expected_errno &&
  selected_seek(fileno(actual),0,SEEK_CUR)==selected_seek(fileno(reference),0,SEEK_CUR) &&
  files_match(fileno(actual),fileno(reference));
}

/* Assert a concrete short count or error while retaining ssize_t at the boundary. */
bool uio_count_is(ssize_t result,int expected) { return result==expected; }

/* Reset only the current positions of the same two live private streams. */
bool uio_rewind(FILE *actual,FILE *reference) {
 return selected_seek(fileno(actual),0,SEEK_SET)==0 && selected_seek(fileno(reference),0,SEEK_SET)==0;
}

/* Check the native current position without narrowing its type. */
bool uio_cursor_is(FILE *actual,UioOffset expected) {
 return selected_seek(fileno(actual),0,SEEK_CUR)==expected;
}
#endif
