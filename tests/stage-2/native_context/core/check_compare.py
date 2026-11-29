# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from certify import compare, Declined


# Read input spellings and expected outcomes from the same external certificate corpus as the reference.
def read_manifest(path):
	return json.loads("\n".join(line for line in path.read_text().splitlines() if not line.startswith("//")))


# Compare exact native decisions and successful counts with the independent Python implementation.
def check(program, manifest):
	spec = read_manifest(manifest)
	with TemporaryDirectory(prefix="context-core-") as temporary:
		callbacks = Path(temporary) / "callbacks.bin"
		for case in spec["cases"]:
			callbacks.write_bytes(b"".join(name.encode() + b"\0" for name in case.get("callbacks", [])))
			serial = manifest.parent / case["serial"]
			parts = [manifest.parent / name for name in case["parts"]]
			expected = None
			try:
				expected = compare(serial.read_text(), [path.read_text() for path in parts], spec["names"], set(case.get("callbacks", [])))
			except Declined:
				pass
			assert bool(case.get("decline")) == (expected is None), case["name"]
			result = subprocess.run([program, callbacks, serial, *parts], capture_output=True, text=True, timeout=180)
			assert not result.stderr, (case["name"], result)
			if expected is None:
				assert result.returncode == 65 and not result.stdout, (case["name"], result)
			else:
				assert result.returncode == 0, (case["name"], result)
				actual = [int(value) for value in result.stdout.split()]
				assert actual == [expected["declarations"], expected["definitions"], 0], (case["name"], actual, expected)
			print(case["name"])


# Optional additional manifests can retain large saved captures without duplicating their bytes in the repository.
def main():
	program = Path(sys.argv[1]).resolve()
	fixtures = Path(__file__).resolve().parent
	spec = read_manifest(fixtures / "cases.jsonc")
	check(program, (fixtures / spec["certificate_manifest"]).resolve())
	for name in sys.argv[2:]:
		check(program, Path(name).resolve())


if __name__ == "__main__":
	main()
