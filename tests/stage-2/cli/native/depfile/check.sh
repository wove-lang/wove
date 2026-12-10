#!/bin/sh
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

set -eu
compiler=$WOVE_RECIPE_COMPILER
python=$WOVE_RECIPE_PYTHON
actions=$WOVE_RECIPE_ACTIONS
fixtures=$WOVE_RECIPE_FIXTURES
provider='provider name #$ü.wove'
mkdir saved

# Keep the ordinary native build arguments identical across all publication modes.
build() {
	mode=$1
	shift
	set -- build main.wove -o program -M program.d --jobs 1 "$@"
	if [ "$mode" != default ]; then
		set -- "$@" "--$mode"
	fi
	"$compiler" "$@"
}

# Capture the exact status and streams without accepting an unrelated failure.
expect_status() {
	expected=$1
	shift
	if "$@" >stdout 2>stderr; then
		actual=0
	else
		actual=$?
	fi
	if [ "$actual" != "$expected" ]; then
		cat stderr >&2
		printf 'expected status %s, received %s\n' "$expected" "$actual" >&2
		exit 1
	fi
	test ! -s stdout
}

# Compare complete published files, identities and modes through the shared host observer.
snapshot() {
	"$python" "$actions" --snapshot "$fixtures/snapshot.jsonc" "$1"
}

# Source failure and a failure after depfile installation preserve the complete prior set.
for mode in default debug release; do
	expect_status 0 build "$mode"
	expect_status 42 ./program
	test -s program.d
	snapshot before.json
	printf '\n(\n' >>"$provider"
	cp "$provider" invalid-input
	expect_status 1 build "$mode"
	"$python" "$actions" --json stderr "$fixtures/extra-root.jsonc"
	cmp "$provider" invalid-input
	snapshot after.json
	cmp before.json after.json
	cp "$fixtures/provider.wove" "$provider"
	mv program saved/program
	mkdir program
	snapshot before.json
	expect_status 1 build "$mode"
	"$python" "$actions" --json stderr "$fixtures/binary-failure.jsonc"
	snapshot after.json
	cmp before.json after.json
	rmdir program
	mv saved/program program
done

# A blocked metadata destination preserves the prior image, depfile and retained set.
mv program.d saved/program.d
mkdir program.d
snapshot before.json
expect_status 1 build default
"$python" "$actions" --json stderr "$fixtures/dependency-failure.jsonc"
snapshot after.json
cmp before.json after.json
rmdir program.d
mv saved/program.d program.d

# Lexically different parent paths sharing one identity must not acquire two locks.
ln -s "$PWD" output-alias
expect_status 0 "$compiler" build main.wove -o program -M output-alias/program.d --jobs 1
rm output-alias

# A genuine disk filename without a portable Make spelling fails before publication.
cp main.wove 'bad\name.wove'
snapshot before.json
expect_status 1 "$compiler" build 'bad\name.wove' -o program --depfile program.d --jobs 1
"$python" "$actions" --json stderr "$fixtures/unsupported-path.jsonc"
snapshot after.json
cmp before.json after.json

# The unbound depfile targets its recorded real output; a scoped override owns alias spelling.
expect_status 0 build default
cat >Makefile <<'MAKE'
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0
OUTPUT ?= program
ifeq ($(BIND),yes)
wove_dep_target := $(OUTPUT)
endif
include program.d
wove_dep_target :=
$(OUTPUT): main.wove
	@"$(WOVEC)" build main.wove -o "$@" --depfile program.d --jobs 1
MAKE
expect_status 0 make -s -q "WOVEC=$compiler" program
snapshot before.json
expect_status 0 make -s "WOVEC=$compiler" program
snapshot after.json
cmp before.json after.json
expect_status 0 make -s -q BIND=yes "OUTPUT=$PWD/program" "WOVEC=$compiler" "$PWD/program"

# An absent input stub must schedule compilation rather than fail in Make's graph reader.
sleep 1
mv "$provider" saved/provider
expect_status 1 make -s -q BIND=yes "OUTPUT=$PWD/program" "WOVEC=$compiler" "$PWD/program"
expect_status 2 make -s BIND=yes "OUTPUT=$PWD/program" "WOVEC=$compiler" "$PWD/program"
"$python" - "$provider" stderr <<'PYTHON'
import json
from pathlib import Path
import sys

raw = Path(sys.argv[2]).read_bytes()
assert raw.endswith(b'\n'), raw
packets = [json.loads(line) for line in raw.splitlines() if line.startswith(b'{')]
assert len(packets) == 1, packets
packet = packets[0]
source = Path('main.wove').read_bytes()
anchor = ('(use wove-file "' + sys.argv[1] + '" (only))').encode()
assert source.count(anchor) == 1
start = source.index(anchor)
assert packet['code'] == 27 and packet['location'] == {
    'kind': 'source', 'file': 'main.wove', 'start': start, 'end': start + len(anchor)}, packet
PYTHON
snapshot after.json
# Moving the provider is a fixture mutation outside the published set.
mv saved/provider "$provider"
snapshot restored.json
cmp before.json restored.json
expect_status 0 make -s BIND=yes "OUTPUT=$PWD/program" "WOVEC=$compiler" "$PWD/program"
expect_status 42 ./program

# Literal default targets preserve the same supported filename bytes as prerequisites.
other='other #$ü'
expect_status 0 "$compiler" build main.wove -o "$other" --depfile other.d --jobs 1
cat >Literal.mk <<'MAKE'
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0
include other.d
other\ \#$$ü:
	@false
MAKE
expect_status 0 make -s -q -f Literal.mk "$other"

# Each include captures its own scoped target even after the caller resets the binding.
cat >Multiple.mk <<'MAKE'
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0
wove_dep_target := $(CURDIR)/program
include program.d
wove_dep_target := $(CURDIR)/other\ \#$$ü
include other.d
wove_dep_target :=
$(CURDIR)/program $(CURDIR)/other\ \#$$ü:
	@false
MAKE
expect_status 0 make -s -q -f Multiple.mk "$PWD/program"
expect_status 0 make -s -q -f Multiple.mk "$PWD/$other"
mv "$provider" saved/provider
expect_status 1 make -s -q -f Multiple.mk "$PWD/program"
expect_status 1 make -s -q -f Multiple.mk "$PWD/$other"
mv saved/provider "$provider"

# Native user headers below build/ remain dependencies rather than generated staging files.
mkdir -p build/user
cp "$fixtures/header.h" build/user/depfile_header.h
cp "$fixtures/native.wove" native.wove
expect_status 0 "$compiler" build native.wove -o build/native -M native.d --jobs 1 --cflag=-Ibuild/user
expect_status 42 build/native
cat >Native.mk <<'MAKE'
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0
include native.d
build/native:
	@false
MAKE
expect_status 0 make -s -q -f Native.mk build/native
mv build/user/depfile_header.h saved/header.h
expect_status 1 make -s -q -f Native.mk build/native
mv saved/header.h build/user/depfile_header.h
