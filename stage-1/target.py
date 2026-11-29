# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Read the Clang target used to build a seed translation unit."""

from functools import cache
import os
import shlex
import subprocess


# Read the same target and deployment that Clang will use on the emitted C.
def compiler_target() -> tuple[str, str, str]:
	program = os.environ.get("WOVE_SEED_CLANG", "clang")
	flags = shlex.split(os.environ.get("WOVE_SEED_CFLAGS", "-std=c11"))
	return clang_target((program, *flags))


# Cache the predefined macros' interpretation for the seed's explicit native argv.
@cache
def clang_target(arguments: tuple[str, ...]) -> tuple[str, str, str]:
	defines = subprocess.check_output(
		[*arguments, "-Qunused-arguments", "-dM", "-E", "-x", "c", "-"], input=b"",
	)
	macros = {}
	# Clang also reports macros with an empty replacement list.
	for line in defines.decode().splitlines():
		name, _, value = line.removeprefix("#define ").partition(" ")
		macros[name] = value
	os_name = "macos" if "__APPLE__" in macros else "linux"
	arch = "aarch64" if "__aarch64__" in macros else "x86_64"
	deployment = macros.get("__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__", "-")
	# Older macOS deployments encode the minor and patch components as one digit each.
	if deployment != "-" and (version := int(deployment)) < 100000:
		deployment = str((version // 100) * 10000 + (version // 10 % 10) * 100 + version % 10)
	return os_name, arch, deployment
