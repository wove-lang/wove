# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Compare complete staged C inputs and real native execution at one source path."""

import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory


# Require the declared status and empty streams for each real compiler and program.
def checked(command, root, environment, expected=0):
	result = subprocess.run(command, cwd=root, env=environment, capture_output=True, timeout=180)
	assert result.returncode == expected and not result.stdout and not result.stderr, result


# Keep the same authored paths across both producers and an independent repeat.
def main(compiler, baseline=None, manifest=None):
	compiler = Path(compiler).resolve()
	baseline = Path(baseline).resolve() if baseline else compiler
	manifest = Path(manifest).resolve() if manifest else Path(__file__).resolve().with_name("parity.jsonc")
	fixtures = manifest.parent
	settings = json.loads("\n".join(line for line in manifest.read_text().splitlines()
		if not line.startswith("//")))
	split = os.sysconf("SC_NPROCESSORS_ONLN") > 1 and not settings.get("combined", False)
	clang = shutil.which(os.environ.get("CLANG", "clang"))
	assert clang is not None
	with TemporaryDirectory(prefix="wove-canonical-parts-parity-") as temporary:
		root = Path(temporary)
		# Reuse checked-in programs, headers, profiles and the existing real-Clang observer.
		for destination, source in settings["files"].items():
			path = root / destination
			path.parent.mkdir(parents=True, exist_ok=True)
			shutil.copyfile(fixtures / source, path)
		(root / "clang").chmod(0o700)
		reference = None
		# Full byte comparison never normalizes C payloads, generated names or source paths.
		for label, producer in (("reference", baseline), ("candidate", compiler), ("repeated", compiler)):
			captured = root / label
			captured.mkdir()
			control = {"program": clang, "log": str(captured / "events.jsonl"), "serial": str(captured / "serial.c"),
				"snapshots": {name: str(captured / name) for name in settings["snapshots"]}}
			(root / "control.json").write_text(json.dumps(control))
			environment = {**os.environ, "CLANG": str(root / "clang"),
				"WOVE_PRODUCTION_CONTROL": str(root / "control.json"), "PYTHONDONTWRITEBYTECODE": "1"}
			checked([producer, "bin", "main.wove", "-o", "out", *settings["arguments"]], root, environment)
			checked([root / "out"], root, environment, settings["exit"])
			events = [json.loads(line) for line in (captured / "events.jsonl").read_text().splitlines()]
			objects = [event for event in events if event["event"] == "start"
				and (event["output"] or "").startswith("object-")]
			assert all(event["status"] == 0 for event in events if event["event"] == "end"), events
			if split:
				assert len(objects) > 1, (label, events)
				parts = {name: (captured / name).read_bytes() for name in settings["snapshots"] if (captured / name).is_file()}
				assert all(name in parts for name in settings["complete_parity"]), parts.keys()
				assert sum(name.startswith(settings["body_pattern"]) for name in parts) == len(objects) - 1
				assert parts["context-serial.c"] == (root / settings["expected_serial"]).read_bytes() + settings["runtime_suffix"].encode()
			else:
				# One-unit capabilities compile the complete original input without a context certificate or separate objects.
				programs = [event for event in events if event["event"] == "start" and event["output"] == "program"]
				assert not objects and len(programs) == 1 and "-c" not in programs[0]["arguments"], events
				assert not any("wvrt_context_certificate" in event["arguments"] for event in events), events
				parts = {"main.c": (captured / "serial.c").read_bytes()}
				assert parts["main.c"] == (root / settings["expected_serial"]).read_bytes() + settings["runtime_suffix"].encode()
			compiled = [data for name, data in parts.items() if name == "main.c" or name.startswith(settings["body_pattern"])]
			assert sum(data.count(b"WVRT_HOST_ENTRY(") for data in compiled) == 1
			# Byte ownership assertions name only this fixture's adapter definitions, never reconstructed C.
			for pattern, count in settings.get("native_patterns", {}).items():
				assert len(re.findall(pattern.encode(), parts["main.c"])) == count, (label, pattern)
			# Every isolated body starts with exactly the fixed interface include and omits native adapters.
			for name, data in parts.items():
				if not name.startswith(settings["body_pattern"]):
					continue
				assert data.startswith(settings["body_prefix"].encode()), (label, name)
				assert all(text.encode() not in data for text in settings.get("body_omits", [])), (label, name)
			# Optional local evidence preserves complete artifacts and command records after temporary cleanup.
			if os.environ.get("WOVE_CANONICAL_PARITY_EVIDENCE"):
				kept = Path(os.environ["WOVE_CANONICAL_PARITY_EVIDENCE"]) / label
				shutil.copytree(captured, kept)
			# The old full serial writer and live Clang certificate remain separate oracles.
			if reference is None:
				reference = parts
			else:
				assert parts == reference, (label, [name for name in parts if parts[name] != reference.get(name)])
	print("complete canonical/native/interface/body bytes, native linkage and deterministic repeat")


if __name__ == "__main__":
	main(*sys.argv[1:])
