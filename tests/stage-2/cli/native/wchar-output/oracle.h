// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stdbool.h>
#include <errno.h>
#include <locale.h>
#include <stdio.h>
#include <unistd.h>
#include <wchar.h>
_Static_assert(__builtin_types_compatible_p(__typeof__(&fputws),
	int (*)(const wchar_t *, FILE *)), "fputws prototype");

// Independently terminate original input, compare raw returns, then read both wide streams to EOF.
static inline bool fixture_contents(FILE *stream, const wchar_t *input, size_t count,
		int actual, int repetitions) {
	if (count > 64 || repetitions < 1 || actual < 0) return false;
	wchar_t expected[65];
	for (size_t index = 0; index < count; ++index) expected[index] = input[index];
	expected[count] = L'\0';
	FILE *reference = tmpfile();
	if (!reference) return false;
	bool valid = fwide(stream, 0) > 0;
	for (int index = 0; index < repetitions; ++index)
		valid = (fputws(expected, reference) == actual) && valid;
	valid = (fflush(stream) == 0) && valid;
	valid = (fflush(reference) == 0) && valid;
	rewind(stream);
	rewind(reference);
	for (int repetition = 0; repetition < repetitions; ++repetition) {
		for (size_t index = 0; index < count; ++index) {
			wint_t observed = fgetwc(stream), native = fgetwc(reference);
			valid = observed == (wint_t)input[index] && native == observed && valid;
		}
	}
	valid = fgetwc(stream) == WEOF && fgetwc(reference) == WEOF && valid;
	valid = feof(stream) && feof(reference) && !ferror(stream) && !ferror(reference) && valid;
	valid = fclose(reference) == 0 && valid;
	return valid;
}

// Use a real read-only stream for a deterministic write failure and preserve libc's exact result and errno.
static inline bool fixture_write_error(const wchar_t *input, size_t count,
		int actual, int saved_errno, int error) {
	if (count == 0 || count > 64) return false;
	wchar_t expected[65];
	for (size_t index = 0; index < count; ++index) expected[index] = input[index];
	expected[count] = L'\0';
	FILE *reference = fopen("oracle.h", "r");
	if (!reference) return false;
	errno = 0;
	int native = fputws(expected, reference);
	int native_errno = errno;
	bool valid = native == EOF && actual == native && saved_errno == native_errno
		&& error != 0 && ferror(reference) != 0;
	fclose(reference);
	return valid;
}

// Match native surrogate handling, including transliteration or an encoding error, and all successful output.
static inline bool fixture_encoding_result(FILE *stream, int actual, int saved_errno, int error) {
	const wchar_t invalid[] = { (wchar_t)0xd800, L'\0' };
	FILE *reference = tmpfile();
	if (!reference) return false;
	errno = 0;
	int native = fputws(invalid, reference);
	int native_errno = errno;
	bool valid = actual == native && (native == EOF ? native_errno == EILSEQ : native >= 0)
		&& saved_errno == native_errno && (error != 0) == (ferror(reference) != 0);
	// A successful native conversion may use a replacement; compare both complete streams without inventing one.
	if (native >= 0 && actual >= 0) {
		errno = 0;
		int actual_flush = fflush(stream);
		int actual_flush_errno = errno;
		errno = 0;
		int native_flush = fflush(reference);
		int native_flush_errno = errno;
		valid = actual_flush == native_flush && actual_flush_errno == native_flush_errno
			&& (ferror(stream) != 0) == (ferror(reference) != 0) && valid;
		rewind(stream);
		rewind(reference);
		bool complete = false;
		// One source character can produce multiple replacement characters; bound the comparison and require EOF.
		for (size_t index = 0; index <= 64; ++index) {
			wint_t observed = fgetwc(stream), expected = fgetwc(reference);
			valid = observed == expected && valid;
			// Both ends must be ordinary EOF, with no trailing or undecodable output.
			if (observed == WEOF || expected == WEOF) {
				complete = true;
				valid = observed == WEOF && expected == WEOF
					&& feof(stream) && feof(reference) && !ferror(stream) && !ferror(reference) && valid;
				break;
			}
		}
		valid = complete && valid;
	}
	fclose(reference);
	return valid;
}

// Establish encoding before orienting a fresh stream; UTF-8 cases run only when an installed locale exists.
static inline bool fixture_locale(int unicode) {
	if (!unicode) return setlocale(LC_CTYPE, "C") != NULL;
	return setlocale(LC_CTYPE, "en_US.UTF-8") != NULL
		|| setlocale(LC_CTYPE, "C.UTF-8") != NULL;
}

// Observe descriptor reuse after the Wove File destructor or explicit consuming fclose.
static inline int fixture_available_descriptor(void) {
	int descriptor = dup(STDIN_FILENO);
	if (descriptor >= 0) close(descriptor);
	return descriptor;
}

// Make any native prefix write observable before a zero-input guard terminates the isolated child.
static inline bool fixture_unbuffered(FILE *stream) {
	return setvbuf(stream, NULL, _IONBF, 0) == 0;
}
