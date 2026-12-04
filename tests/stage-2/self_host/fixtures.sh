#!/bin/sh
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

# This fragment shares the disposable project and artifact helpers from check.sh.
# Read structured Wove diagnostics without examining generated native source.
check_missing_location() {
	"$python" - "$1" "$2" "${3:-27}" <<'PYTHON'
import json
from pathlib import Path
import sys

packets = []
# Make may append its own terminal failure after the original diagnostic packet.
for line in Path(sys.argv[1]).read_text().splitlines():
    try:
        packets.append(json.loads(line))
    except json.JSONDecodeError:
        pass
assert any(packet.get("code") == int(sys.argv[3]) and
    packet.get("location", {}).get("file") == sys.argv[2] for packet in packets), packets
PYTHON
}

# These fixture-input checks reuse the just-built final product without rebuilding its bootstrap.
# Compiler-stage freshness was checked separately before this fragment.
cp "$output/wovec" "$work/final-fixture-compiler"

# Keep the selected final compiler explicit while preserving the original native flags.
build_fixture() {
	build "TEST_COMPILER=$work/final-fixture-compiler" "$@"
}

# General final-bin fixtures retain their complete C products in the documented cache.
live=stage-2/ast/live
live_import=stage-2/clang/query.wove
live_unit=stage-2/ast/.wovec-cache/default/live/bin/modules
products="$live $live_unit"
build_fixture "$output/$live"
save_products
build_fixture "$output/$live"
check_unchanged
sleep 1
printf '\n' >> "$live_import"
build_fixture "$output/$live"
"$python" "$retained_checks" newer "$output/$live_unit" "$work/before/$live_unit"

# A newly embedded path is discovered through the normal live source inventory.
new_asset=stage-2/clang/incremental/nested/probe_header.tmpl.h
mkdir -p "$(dirname "$new_asset")"
cp "$asset" "$new_asset"
sleep 1
sed 's|/clang/templates/|/clang/incremental/nested/|g' stage-2/c/probe.wove > "$work/probe"
cp "$work/probe" stage-2/c/probe.wove
build_fixture "$output/$live"
save_products
sleep 1
printf '\n' >> "$new_asset"
build_fixture "$output/$live"
"$python" "$retained_checks" different "$output/$live_unit" "$work/before/$live_unit"

# Missing source and asset inputs must preserve the executable and full retained C.
save_products
# Directory-inventory prerequisites must also work with Make's whole-second timestamps.
sleep 1
mv "$live_import" "$work/live-import"
if build_fixture "$output/$live" > "$work/live-failure" 2>&1; then
	printf 'live Clang fixture accepted a missing import\n' >&2
	exit 1
fi
check_missing_location "$work/live-failure" tests/support/ast/live.wove
check_unchanged
mv "$work/live-import" "$live_import"
sleep 1
mv "$new_asset" "$work/live-template"
if build_fixture "$output/$live" > "$work/live-failure" 2>&1; then
	printf 'live Clang fixture accepted a missing embed\n' >&2
	exit 1
fi
check_missing_location "$work/live-failure" stage-2/c/probe.wove 67
check_unchanged
mv "$work/live-template" "$new_asset"

# The source transport discovers imports added outside its original file closure.
scanner="$output/stage-2/source_scan"
scanner_unit="$output/stage-2/.wovec-cache/default/source_scan/bin/modules"
scanner_provider='tests/stage-2/new/nested/scanner provider.wove'
scanner_importer=stage-2/source/expectations.wove
absolute=$(pwd -P)

# Insert an active Wove import while retaining the importer's existing contents.
add_scanner_import() {
	sed "/(use wove-file \".\\/scan.wove\"/i\\
	(use wove-file \"../../$1\" (only))
" "$scanner_importer" > "$work/scanner-importer"
	cp "$work/scanner-importer" "$scanner_importer"
}

# Absolute output paths must preserve prior artifacts when an active import is absent.
check_missing_scanner_import() {
	if build_fixture "BUILD_DIR=$absolute/$output" "$absolute/$scanner" > "$work/scanner-failure" 2>&1; then
		printf 'scanner accepted a missing transitive import\n' >&2
		exit 1
	fi
	check_missing_location "$work/scanner-failure" "$scanner_importer"
	check_unchanged
}

build_fixture "$scanner"
mkdir -p "$(dirname "$scanner_provider")"
cp stage-2/c/identifiers.wove "$scanner_provider"
sleep 1
add_scanner_import "$scanner_provider"
build_fixture "$scanner"
"$scanner"
products="stage-2/source_scan stage-2/.wovec-cache/default/source_scan/bin/modules"
save_products
sleep 1
cp stage-2/text/boolean.wove "$scanner_provider"
build_fixture "$scanner"
"$python" "$retained_checks" newer "$scanner_unit" "$work/before/stage-2/.wovec-cache/default/source_scan/bin/modules"
"$python" "$retained_checks" different "$scanner_unit" "$work/before/stage-2/.wovec-cache/default/source_scan/bin/modules"
save_products
build_fixture "$scanner"
check_unchanged
sleep 1
mv "$scanner_provider" "$work/scanner-provider"
check_missing_scanner_import

# Both active paths to the same inode remain required even when their storage is shared.
scanner_alias=tests/stage-2/new/nested/alias.wove
mv "$work/scanner-provider" "$scanner_provider"
ln "$scanner_provider" "$scanner_alias"
sleep 1
add_scanner_import "$scanner_alias"
build_fixture "$scanner"
save_products
sleep 1
mv "$scanner_alias" "$work/scanner-hardlink"
check_missing_scanner_import
mv "$work/scanner-hardlink" "$scanner_alias"

# The standalone archive retains the existing supplied-graph dependency sidecar protocol.
runner="$output/stage-2/test/runner.c"
runner_deps="$runner.d"
build_fixture "$output/stage-2/test/libwove_test.a"
cp -p "$runner_deps" "$work/runner-deps"
mv "$runner_deps" "$work/missing-runner-deps"
build_fixture "$runner"
cmp "$runner_deps" "$work/runner-deps"
# Bring the object/archive up to date after deliberately regenerating their C input.
build_fixture "$output/stage-2/test/libwove_test.a"
products="stage-2/test/runner.c stage-2/test/runner.c.d stage-2/test/runner.o stage-2/test/libwove_test.a"
save_products
build_fixture -W "$runner_deps" "$output/stage-2/test/libwove_test.a"
check_unchanged

# Utility executables keep final-bin source inventory and independent unchanged behavior.
hash=stage-2/hashing/fnv1a
json=stage-2/json/utf8
hash_unit=stage-2/hashing/.wovec-cache/default/fnv1a/bin/modules
json_unit=stage-2/json/.wovec-cache/default/utf8/bin/modules
hash_products="$hash $hash_unit"
json_products="$json $json_unit"
products="$hash_products $json_products"
build_fixture "$output/$hash" "$output/$json"
save_products
build_fixture "$output/$hash" "$output/$json"
check_unchanged
utility_importer=stage-2/hashing/fnv1a.wove
utility_provider=stage-2/hashing/incremental/nested/provider.wove
mkdir -p "$(dirname "$utility_provider")"
cp stage-2/text/boolean.wove "$utility_provider"
sleep 1
sed '/(let fnv1a_seed/i\
	(use wove-file "./incremental/nested/provider.wove" (only))
' "$utility_importer" > "$work/utility-importer"
cp "$work/utility-importer" "$utility_importer"
build_fixture "$output/$hash" "$output/$json"
cp -Rp "$output/$hash_unit" "$work/hash-before"
sleep 1
cp stage-2/c/identifiers.wove "$utility_provider"
build_fixture "$output/$hash" "$output/$json"
"$python" "$retained_checks" different "$output/$hash_unit" "$work/hash-before"
# Conservative shared prerequisites may rebuild JSON; its complete products must remain equal.
for product in $json_products; do
	"$python" "$retained_checks" equal "$output/$product" "$work/before/$product"
done
products="$hash_products $json_products"
save_products
sleep 1
mv "$utility_provider" "$work/utility-provider"
if build_fixture "$output/$hash" > "$work/utility-failure" 2>&1; then
	printf 'hashing fixture accepted a missing transitive import\n' >&2
	exit 1
fi
check_missing_location "$work/utility-failure" "$utility_importer"
check_unchanged
