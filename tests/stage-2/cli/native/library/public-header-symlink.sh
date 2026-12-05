#!/bin/sh
# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

set -eu

# Stage the fixture-owned link or verify its exact original target after rejection.
case "${1-}" in
	prepare)
		ln -s user.h libscalars.h
		;;
	verify)
		test -L libscalars.h
		test "$(readlink libscalars.h)" = user.h
		;;
	*) exit 2 ;;
esac
