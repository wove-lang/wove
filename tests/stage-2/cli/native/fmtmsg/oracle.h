/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#ifndef WOVE_TEST_FMTMSG_ORACLE_H
#define WOVE_TEST_FMTMSG_ORACLE_H

#include <fmtmsg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* Compare each selected integer constant to the value from this C header. */
static inline int fixture_fmtmsg_values(const int32_t *values)
{
	static const int32_t native[] = {
		MM_HARD, MM_SOFT, MM_FIRM, MM_APPL, MM_UTIL, MM_OPSYS,
		MM_RECOVER, MM_NRECOV, MM_PRINT, MM_CONSOLE, MM_NOSEV, MM_HALT,
		MM_ERROR, MM_WARNING, MM_INFO, MM_NULLSEV, MM_OK, MM_NOMSG, MM_NOCON, MM_NOTOK,
	};
	/* Return the one-based constant index if it differs. */
	for (uint32_t index = 0; index < sizeof(native) / sizeof(native[0]); ++index) {
		if (values[index] != native[index])
			return (int)index + 1;
	}
	return 0;
}

/* Preserve the native long classification constant independently of int flags. */
static inline bool fixture_fmtmsg_null_classification(long value)
{
	return value == MM_NULLMC;
}

/* Redirect only this isolated fixture's stderr into its owned observation file. */
static inline bool fixture_fmtmsg_begin(void)
{
	return freopen("fmtmsg.actual.stderr", "w", stderr) != NULL;
}

/* Observe real output without freezing the native platform's formatting. */
static inline bool fixture_fmtmsg_has_output(void)
{
	if (fflush(stderr) != 0) return false;
	return ftell(stderr) > 0;
}

/* Compare the direct Wove call with a native call retaining all six operands. */
static inline bool fixture_fmtmsg_matches(int observed, long classification,
	const char *label, int severity, const char *text, const char *action,
	const char *tag)
{
	/* This fixture deliberately qualifies stderr-only and no-output channels. */
	if ((classification & MM_CONSOLE) != 0) return false;
	if (fflush(stderr) != 0) return false;
	if (freopen("fmtmsg.reference.stderr", "w", stderr) == NULL) return false;
	int expected = fmtmsg(classification, label, severity, text, action, tag);
	if (fflush(stderr) != 0) return false;
	FILE *actual = fopen("fmtmsg.actual.stderr", "rb");
	FILE *reference = fopen("fmtmsg.reference.stderr", "rb");
	/* Close any successfully opened reader before reporting an observation error. */
	if (actual == NULL || reference == NULL) {
		if (actual != NULL) fclose(actual);
		if (reference != NULL) fclose(reference);
		return false;
	}
	bool same = observed == expected;
	/* Compare the public output bytes, including omissions and native LF framing. */
	for (;;) {
		int left = fgetc(actual);
		int right = fgetc(reference);
		if (left != right) same = false;
		if (left == EOF || right == EOF) break;
	}
	if (ferror(actual) || ferror(reference)) same = false;
	if (fclose(actual) != 0) same = false;
	if (fclose(reference) != 0) same = false;
	return same;
}

#endif
