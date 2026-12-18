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

# Keep the native observation ledger independent of the allocation hooks.
"$clang" "$@" -c "$fixtures/probe.c" -o "$build/probe.o"
while IFS= read -r flag || [ -n "$flag" ]; do
	case "$flag" in
		''|\#*) continue ;;
		*) set -- "$@" "$flag" ;;
	esac
done < "$fixtures/pool.flags"

# Instrument the array allocator used by the Wove pool, including fallible submissions.
"$clang" "$@" -I "$root/runtime" -c "$root/runtime/wove_runtime.c" -o "$build/runtime.o"

# All subjects share one runtime setup while retaining independent process-local ledgers.
for subject in retained ready map; do
	# Emit directly through the Python seed, independently of TEST_COMPILER.
	"$python" "$root/stage-1/wovec.py" "$fixtures/$subject.wove" > "$build/$subject.c"
	# Link the native ledger into each emitted subject with the same external flags.
	"$clang" "$@" -I "$root/runtime" -I "$fixtures" "$build/$subject.c" \
		"$build/probe.o" "$build/runtime.o" -o "$build/$subject"
	# Reuse the common exact status/stream recipe for the manifest-owned argument vectors.
	"$python" "$root/tests/stage-2/cli/native/host_recipe.py" "$build/$subject" "$fixtures/cases.jsonc"
done
printf '%s\n' "$build"
