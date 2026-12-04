#!/bin/sh
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

set -eu
compiler=$WOVE_RECIPE_COMPILER
python=$WOVE_RECIPE_PYTHON
actions=$WOVE_RECIPE_ACTIONS
fixtures=$WOVE_RECIPE_FIXTURES

# Execute the configured native tool with its complete host-owned prefix.
native() { "$python" "$actions" --native "$@"; }

# Compare the actual application status and byte-exact empty streams.
run42() {
	actual=0
	"$@" >run.out 2>run.err || actual=$?
	test "$actual" = 42
	test ! -s run.out
	test ! -s run.err
}

triple=$(native -print-target-triple)
sdk=/
if [ "$(uname -s)" = Darwin ]; then sdk=$(xcrun --show-sdk-path); fi
"$python" "$actions" --values host.json triple "$triple" sdk "$sdk"
CLANG="$PWD/clang observer"
WOVE_CLANG_LOG="$PWD/clang.jsonl"
WOVE_REAL_CLANG=$WOVE_RECIPE_NATIVE_PREFIX
export CLANG WOVE_CLANG_LOG WOVE_REAL_CLANG

# The real foreign helper requires configured macro/include operands at the selected target and SDK.
"$compiler" build main.wove --clear-cflags '--cflag=-Iconfigured headers' \
	--define=WOVE_REQUIRED_MACRO=40 --ldflag=-target "--ldflag=$triple" \
	--ldflag=-isysroot "--ldflag=$sdk" '--link=caller helper.c' -o program
run42 ./program
"$python" "$actions" --calls "$fixtures/calls-executable.jsonc" host.json

# A real native consumer checks shared-library ABI; both actions retain PIC and visibility defaults.
: >"$WOVE_CLANG_LOG"
"$compiler" build library.wove --clear-cflags '--cflag=-Iconfigured headers' \
	--define=WOVE_REQUIRED_MACRO=40 '--link=caller helper.c'
"$python" "$actions" --calls "$fixtures/calls-library.jsonc"
native -std=c11 consumer.c ./libforeign "-Wl,-rpath,$PWD" -o consumer
run42 ./consumer
