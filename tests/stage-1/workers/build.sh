#!/bin/sh
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

# Build the seed-native subject; the shared host recipe owns all case observations.
set -eu
root=$1
python=$2
clang=$3
build=$4
fixtures="$root/tests/stage-1/workers"
mkdir -p "$build"
build=$(mktemp -d "$build/run.XXXXXX")
build=$(CDPATH= cd -- "$build" && pwd -P)

# Keep every native argument in external data without splitting paths or flags.
set --
while IFS= read -r flag || [ -n "$flag" ]; do
	case "$flag" in
		''|\#*) continue ;;
		*) set -- "$@" "$flag" ;;
	esac
done < "$fixtures/native.flags"

# Emit directly through the Python seed, independently of TEST_COMPILER.
"$python" "$root/stage-1/wovec.py" "$fixtures/retained.wove" > "$build/retained.c"

# Interpose only the runtime translation unit, leaving the oracle's real host calls intact.
(
	while IFS= read -r flag || [ -n "$flag" ]; do
		case "$flag" in
			''|\#*) continue ;;
			*) set -- "$@" "$flag" ;;
		esac
	done < "$fixtures/runtime.flags"
	"$clang" "$@" -I "$root/runtime" -c "$root/runtime/wove_runtime.c" -o "$build/runtime.o"
)

# Link the native ledgers into the emitted seed program with the same external flags.
"$clang" "$@" -I "$root/runtime" -I "$fixtures" "$build/retained.c" \
	"$fixtures/probe.c" "$build/runtime.o" -o "$build/retained"

# Reuse the common exact status/stream recipe for the manifest-owned argument vectors.
"$python" "$root/tests/stage-2/cli/native/host_recipe.py" "$build/retained" "$fixtures/cases.jsonc"
printf '%s\n' "$build"
