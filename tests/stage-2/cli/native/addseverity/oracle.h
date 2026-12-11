/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_TEST_ADDSEVERITY_ORACLE_H
#define WOVE_TEST_ADDSEVERITY_ORACLE_H
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Capture only this isolated program's fmtmsg stderr. */
static inline bool fixture_severity_begin(void)
{
	return freopen("severity.actual.stderr", "w", stderr) != NULL;
}

/* Observe the registered text without freezing native fmtmsg formatting. */
static inline bool fixture_severity_has_text(const char *text)
{
	if (fflush(stderr) != 0) return false;
	FILE *input = fopen("severity.actual.stderr", "rb");
	if (input == NULL) return false;
	size_t width = strlen(text);
	char *window = malloc(width == 0 ? 1 : width);
	/* Every failure closes the fixture-owned reader. */
	if (window == NULL) {
		fclose(input);
		return false;
	}
	size_t filled = 0;
	bool found = false;
	int byte;
	/* A sliding byte window handles matches across arbitrary native line breaks. */
	while ((byte = fgetc(input)) != EOF) {
		/* Keep the most recent needle-width bytes without imposing an output limit. */
		if (filled == width && width > 0) {
			memmove(window, window + 1, width - 1);
			--filled;
		}
		if (width > 0) window[filled++] = (char)byte;
		if (filled == width && memcmp(window, text, width) == 0) found = true;
	}
	bool valid = !ferror(input);
	free(window);
	if (fclose(input) != 0) valid = false;
	return valid && found;
}
#endif
