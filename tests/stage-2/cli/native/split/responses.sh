#!/bin/sh
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

. "$WOVE_RECIPE_FIXTURES/check.sh"

# CLI link responses remain opaque, while explicit target/SDK flags and compiler responses retain their stages.
: >"$WOVE_CLANG_LOG"
"$compiler" build main.wove --clear-cflags --cflag=@compile.rsp \
	--ldflag=-target "--ldflag=$triple" --ldflag=-isysroot "--ldflag=$sdk" \
	--ldflag=@foreign.rsp -o response-cli
run42 ./response-cli
"$python" "$actions" --calls "$fixtures/calls-response.jsonc"
"$python" "$actions" --calls "$fixtures/calls-response-target.jsonc" host.json
"$python" "$actions" --calls "$fixtures/calls-response-context.jsonc"
# Clang emits one comma-terminated JSON fragment per generated compilation.
sed 's/,$//' 'response db.json' >response-db.jsonl
test -s response-db.jsonl
while IFS= read -r record; do
	printf '%s\n' "$record" >response-db.json
	"$python" "$actions" --json response-db.json "$fixtures/response-database.jsonc"
done <response-db.jsonl

# A caller-supplied mixed assembly/C response cannot make its first input stand in for the generated C context.
if [ "$(uname -s)" = Linux ]; then
	printf '\n.section .note.GNU-stack,""\n' >>foreign-assembly.s
fi
: >"$WOVE_CLANG_LOG"
"$compiler" build main.wove --clear-cflags --cflag=@compile.rsp --ldflag=@mixed.rsp -o response-mixed >mixed.out 2>mixed.err
test ! -s mixed.out
# Clang may diagnose the caller's final language reset after its last input, as in the combined invocation.
if [ -s mixed.err ]; then
	grep -Fx "clang: warning: '-x none' after last input file has no effect [-Wunused-command-line-argument]" mixed.err >/dev/null
	test "$(wc -l <mixed.err)" -eq 1
fi
run42 ./response-mixed
"$python" "$actions" --calls "$fixtures/calls-response-mixed.jsonc"
# Clang emits one comma-terminated JSON fragment per generated compilation.
sed 's/,$//' 'response db.json' >response-db.jsonl
test -s response-db.jsonl
while IFS= read -r record; do
	printf '%s\n' "$record" >response-db.json
	"$python" "$actions" --json response-db.json "$fixtures/response-database.jsonc"
done <response-db.jsonl

# Only Clang expands the target/SDK response; its effective generated frontend context remains explicit.
head -n 1 "$fixtures/foreign.rsp" >target.rsp
printf '%s\n' '-target' "\"$triple\"" '-isysroot' "\"$sdk\"" >>target.rsp
: >"$WOVE_CLANG_LOG"
"$compiler" build main.wove --clear-cflags --cflag=@compile.rsp \
	--ldflag=@target.rsp '--link=caller helper.c' -o response-target
run42 ./response-target
"$python" "$actions" --calls "$fixtures/calls-response-sdk.jsonc" host.json

# The declared bridge's required include directory exists only inside this linker response.
: >"$WOVE_CLANG_LOG"
"$compiler" build main.wove --clear-cflags --define=WOVE_REQUIRED_MACRO=40 \
	--ldflag=@include.rsp '--link=caller helper.c' -o response-include
run42 ./response-include
"$python" "$actions" --calls "$fixtures/calls-response-include.jsonc"

# The selected profile's opaque linker response follows the same executable and library route.
cp "$fixtures/response-project.jsonc" wovec.jsonc
: >"$WOVE_CLANG_LOG"
"$compiler" build main.wove -o response-profile
run42 ./response-profile
"$python" "$actions" --calls "$fixtures/calls-response.jsonc"

# Named profile responses preserve both frontend-only SDK settings and a required bridge include.
for profile in target-response include-response; do
	: >"$WOVE_CLANG_LOG"
	"$compiler" build main.wove "--profile=$profile" -o "profile-$profile"
	run42 "./profile-$profile"
	case "$profile" in
		target-response) "$python" "$actions" --calls "$fixtures/calls-response-sdk.jsonc" host.json ;;
		include-response) "$python" "$actions" --calls "$fixtures/calls-response-include.jsonc" ;;
	esac
done
: >"$WOVE_CLANG_LOG"
"$compiler" build library.wove --profile=include-response
run42 ./consumer
"$python" "$actions" --calls "$fixtures/calls-response-include.jsonc"

# Native context failure preserves previous image/C and outside artifacts and never starts object compilation.
cp "$fixtures/response-project.jsonc" outside.json
"$python" "$actions" --snapshot "$fixtures/snapshot-response.jsonc" context-before.json
for failure in symlink status; do
	: >"$WOVE_CLANG_LOG"
	actual=0
	WOVE_CLANG_AFTER_SUCCESS="@$fixtures/mutate-context-$failure.jsonc" \
		"$compiler" build main.wove -o response-profile >compile.out 2>compile.err || actual=$?
	test ! -s compile.out
	case "$failure" in
		symlink) test "$actual" = 1 ;;
		status) test "$actual" = 17 ;;
	esac
	"$python" "$actions" --json compile.err "$fixtures/context-$failure-failure.jsonc"
	"$python" "$actions" --calls "$fixtures/calls-reservation.jsonc"
	"$python" "$actions" --snapshot "$fixtures/snapshot-response.jsonc" context-after.json
	cmp context-before.json context-after.json
	test -z "$(find . -maxdepth 1 -name '.wovec-bin.*' -print)"
done
