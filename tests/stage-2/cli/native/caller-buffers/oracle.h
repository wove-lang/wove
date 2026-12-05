// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <sys/types.h>
#include <stdio.h>
#include <net/if.h>
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
// Initialize storage and its independent one-character suffix guard.
static inline void buffer_fill(char *data, unsigned count) { memset(data, 0x5a, count); }
// Verify the suffix which lies outside the native-required prefix.
static inline bool buffer_guard(const char *data, unsigned count) { return count && data[count - 1] == 0x5a; }
// Read the actual native caller-buffer result without opening a terminal.
static inline bool terminal_matches(const void *bytes, unsigned count) {
    char native[L_ctermid];
    char *(*volatile native_call)(char *) = ctermid;
    char *result = native_call(native);
    return result == native && strlen(native) == count && memcmp(native, bytes, count) == 0;
}
// Read the actual static result after the Wove snapshot has escaped its native backing.
static inline bool terminal_null_matches(const void *bytes, unsigned count) {
    char *(*volatile native_call)(char *) = ctermid;
    char *result = native_call(NULL);
    return result && strlen(result) == count && memcmp(result, bytes, count) == 0;
}
// Produce a present empty string through the same required native capacity.
static inline char *terminal_empty(char *data) { data[0] = 0; return data; }
// Select a real interface from the native table and release the table immediately.
static inline unsigned interface_index(void) {
    struct if_nameindex *table = if_nameindex();
    if (!table) { return 0; }
    unsigned index = table[0].if_index;
    if_freenameindex(table);
    return index;
}
// Compare copied output and raw failure errno with the original native interface call.
static inline bool interface_matches(unsigned index, const void *bytes, unsigned count, bool absent, int actual_errno) {
    char native[IF_NAMESIZE];
    errno = 0;
    char *(*volatile native_call)(unsigned, char *) = if_indextoname;
    char *result = native_call(index, native);
    if (!result) { return absent && actual_errno == errno; }
    return result == native && !absent && strlen(native) == count && memcmp(native, bytes, count) == 0;
}
