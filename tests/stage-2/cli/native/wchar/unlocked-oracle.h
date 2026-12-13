// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_UNLOCKED_WIDE_ORACLE_H
#define WOVE_UNLOCKED_WIDE_ORACLE_H
#include "multibyte-oracle.h"
#include <stdio.h>
#include <unistd.h>
// Find the next native descriptor without leaking the probe stream.
static inline int unlocked_descriptor(void) {
    int descriptor = dup(STDIN_FILENO);
    if (descriptor >= 0) close(descriptor);
    return descriptor;
}
// Populate an independent wide stream with ASCII, NUL and a locale-selected full character.
static inline FILE *unlocked_input(wchar_t last) {
    FILE *stream = tmpfile();
    if (!stream) return NULL;
    if (fputwc(L'A', stream) == WEOF || fputwc(0, stream) == WEOF || fputwc(last, stream) == WEOF) {
        fclose(stream);
        return NULL;
    }
    rewind(stream);
    return stream;
}
// Compare a write's complete return and errno with the independent original locked native call.
static inline bool unlocked_written(FILE *stream, wchar_t character, wint_t result, int saved_errno) {
    FILE *reference = tmpfile();
    if (!reference) return false;
    errno = EDOM;
    wint_t expected = fputwc(character, reference);
    int expected_errno = errno;
    fclose(reference);
    if (result != expected || saved_errno != expected_errno || result == WEOF) return false;
    rewind(stream);
    return fgetwc(stream) == (wint_t)character && fgetwc(stream) == WEOF && feof(stream) && !ferror(stream);
}
// Compare original failure and errno on independent read-only streams.
static inline bool unlocked_write_failed(wchar_t character, wint_t result, int saved_errno, int error) {
    FILE *reference = fopen("user.h", "r");
    if (!reference) return false;
    errno = EDOM;
    wint_t expected = fputwc(character, reference);
    int expected_errno = errno;
    int expected_error = ferror(reference);
    fclose(reference);
    return result == expected && result == WEOF && saved_errno == expected_errno && error == expected_error && error;
}
static wchar_t *unlocked_original;
// Record the actual original writable slice before its result retains the exclusive lender.
static inline void unlocked_track(wchar_t *buffer, size_t count) {
    unlocked_original = count == 3 ? buffer : NULL;
}
// Compare actual native pointer identity without granting Wove pointee access.
static inline bool unlocked_pointer(wchar_t *result) { return result == unlocked_original && result != NULL; }
// Supply a newline-terminated native stream independently of the Wove destination.
static inline FILE *unlocked_line(void) {
    FILE *stream = tmpfile();
    if (!stream) return NULL;
    if (fputws(L"A\nZ", stream) < 0) {
        fclose(stream);
        return NULL;
    }
    rewind(stream);
    return stream;
}
// Compare the native string output result, errno and exact characters with a direct original call.
static inline bool unlocked_string(FILE *stream, int result, int saved_errno) {
    FILE *reference = tmpfile();
    if (!reference) return false;
    errno = EDOM;
    int expected = fputws(L"A\u00e9", reference);
    int expected_errno = errno;
    fclose(reference);
    if (result != expected || result < 0 || saved_errno != expected_errno) return false;
    rewind(stream);
    return fgetwc(stream) == L'A' && fgetwc(stream) == 0xe9 && fgetwc(stream) == WEOF && !ferror(stream);
}
#endif
