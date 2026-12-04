#!/bin/sh
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

. "$WOVE_RECIPE_FIXTURES/check.sh"

# Reproduce an assembler job before a C job whose dependency graph contains SDK-relative paths.
mkdir headers
cp 'configured headers/foreign.h' 'configured headers/required.h' headers/
printf '#include <stdint.h>\n' >helper.c
cat 'caller helper.c' >>helper.c
: >empty.s
printf '%s\n' '-x assembler empty.s -x c helper.c -x none' >mixed.rsp
: >"$WOVE_CLANG_LOG"
"$compiler" build main.wove --clear-cflags --cflag=-Iheaders \
	--define=WOVE_REQUIRED_MACRO=40 --ldflag=-isysroot "--ldflag=$sdk" \
	--ldflag=@mixed.rsp -o out >mixed.out 2>mixed.err
test ! -s mixed.out
# The trailing language reset is the caller's original Clang warning and must be relayed once.
grep -Fx "clang: warning: '-x none' after last input file has no effect [-Wunused-command-line-argument]" mixed.err >/dev/null
test "$(wc -l <mixed.err)" -eq 1
run42 ./out
"$python" "$actions" --calls "$fixtures/calls-response-sdk-mixed.jsonc" host.json
