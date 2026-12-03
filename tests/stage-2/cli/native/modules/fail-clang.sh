#!/bin/sh
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

# Forward selection/probe work and reject only the requested real native phase.
compile=0
for argument do
	if [ "$argument" = -c ]; then compile=1; fi
done
if [ "$compile" = 1 ]; then
	if [ "$WOVE_FAILURE_PHASE" = compile ]; then exit 7; fi
else
	for argument do
		case "$argument" in
			*.o) if [ "$WOVE_FAILURE_PHASE" = link ]; then exit 7; fi ;;
		esac
	done
fi
exec "$WOVE_TEST_CLANG" "$@"
