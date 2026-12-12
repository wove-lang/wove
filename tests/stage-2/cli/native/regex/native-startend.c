// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#define _GNU_SOURCE 1
#include <regex.h>
#include <stdint.h>
#include <stdlib.h>

// Preserve the successful raw extension call that ASan's regexec interceptor cannot model.
int main(void)
{
#if defined(REG_STARTEND)
	char *source = malloc(4);
	// Keep every physical input byte nonzero, including the guard beyond the original window.
	if (source == NULL) {
		return 1;
	}
	source[0] = 'z';
	source[1] = 'a';
	source[2] = 'b';
	source[3] = 'b';
	regex_t compiled;
	// A failed native compile never creates a regfree obligation.
	if (regcomp(&compiled, "b", REG_EXTENDED | REG_NOSUB) != 0) {
		free(source);
		return 2;
	}
	regmatch_t records[3] = {{71, 79}, {2, 3}, {71, 79}};
	// Volatile preserves the actual native maximum while avoiding a static output-size assumption under NOSUB.
	volatile size_t original_count = SIZE_MAX;
	const int result = regexec(&compiled, source, original_count, records + 1,
		REG_STARTEND | REG_NOTBOL | REG_NOTEOL);
	const int preserved = source[0] == 'z' && source[1] == 'a'
		&& source[2] == 'b' && source[3] == 'b'
		&& records[0].rm_so == 71 && records[0].rm_eo == 79
		&& records[2].rm_so == 71 && records[2].rm_eo == 79;
	regfree(&compiled);
	free(source);
	return result == 0 && preserved ? 42 : 3;
#else
	return 77;
#endif
}
