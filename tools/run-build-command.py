# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Show an exact compiler build command even under silent Make, then execute it."""

import os
import shlex
import sys


# Keep argument boundaries and optional C-output redirection identical to the displayed command.
def main():
	command = sys.argv[1:]
	destination = None
	# Seed emission writes a private C file while its command remains visible on stderr.
	if command[:1] == ["--stdout"]:
		destination, marker, *command = command[1:]
		assert marker == "--"
	line = shlex.join(command)
	# Quote the redirection path with the same shell spelling used for command arguments.
	if destination is not None:
		line += " > " + shlex.quote(destination)
	print(line, file=sys.stderr, flush=True)
	# Transfer the private file descriptor before replacing this helper with the requested tool.
	if destination is not None:
		# Close the original file object after stdout owns its duplicated descriptor.
		with open(destination, "wb") as output:
			os.dup2(output.fileno(), 1)
	os.execvp(command[0], command)


# Run only when Make invokes the helper directly.
if __name__ == "__main__":
	main()
