#!/bin/sh
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

set -eu
printf '%s\n' "$WOVE_GIT_TEST_MODE" >"$WOVE_GIT_TEST_ROOT/git-fired"

# Emit a complete root independently from the injected status failure.
if [ "$2" = rev-parse ]; then
	printf '%s\n' "$WOVE_GIT_TEST_ROOT"
	exit 0
fi

# A valid first destination cannot authorize publication before a malformed tail is rejected.
case "$WOVE_GIT_TEST_MODE" in
	large-status)
		row=0
		# Keep the selected destination after a substantial complete protocol prefix.
		while [ "$row" -lt 256 ]; do
			printf '?? ignored-%s.json\000' "$row"
			row=$((row + 1))
		done
		printf '?? main.wove\000' ;;
	nested-directory) printf '?? tests/nested/\000?? main.wove\000' ;;
	valid-status) printf '?? main.wove\000' ;;
	missing-rename-origin) printf '?? main.wove\000R  renamed.wove\000' ;;
	unknown-status) printf 'ZZ main.wove\000' ;;
	truncated-path) printf '?? main.wove' ;;
	failed-query) printf 'fixture Git query failed\n' >&2; exit 7 ;;
	*) exit 99 ;;
esac
