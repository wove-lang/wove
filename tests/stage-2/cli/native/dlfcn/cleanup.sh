#!/bin/sh
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0
set -eu
compiler=$WOVE_RECIPE_COMPILER
python=$WOVE_RECIPE_PYTHON
actions=$WOVE_RECIPE_ACTIONS

# Preserve the configured native tool's complete argument prefix.
native() { "$python" "$actions" --native "$@"; }

# Verify lexical cleanup in the application, then retain byte-exact lifecycle output.
run42() {
 status=0
 "$@" >run.out 2>run.err || status=$?
 test "$status" = 42
 test ! -s run.out
 test ! -s run.err
 printf 'LULULU' >expected.events
 cmp expected.events loader.events
}

# The image is never linked into the consumer; only real loader calls acquire it.
case $(uname -s) in
 Darwin) native -std=c17 -O3 -Wall -Wextra -Wpedantic -Werror -dynamiclib image.c -o image.library ;;
 *) native -std=c17 -O3 -Wall -Wextra -Wpedantic -Werror -shared -fPIC image.c -o image.library ;;
esac
if [ "$(uname -s)" = Linux ]; then
 "$compiler" build main.wove --ldlib=dl -o out
else
 "$compiler" build main.wove -o out
fi
run42 ./out ./image.library

# GNU runtime controls execute only when the real target declares dlmopen.
if [ "$(uname -s)" = Linux ] && native -std=c17 -D_GNU_SOURCE -Werror -fsyntax-only gnu-probe.c >available.out 2>available.err; then
 rm loader.events
 "$compiler" build gnu.wove --define=_GNU_SOURCE=1 --ldlib=dl -o gnu
 run42 ./gnu ./image.library
fi
