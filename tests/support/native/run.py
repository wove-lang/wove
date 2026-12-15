# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Run external native-test manifests and retain uninterpreted host observations."""

import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory


# Expand named host paths without changing argument boundaries or empty arguments.
def text(value, values):
	result = str(value)
	# Values may refer to another manifest value or a host-provided workspace path.
	for _ in range(16):
		expanded = result.format_map(values)
		if expanded == result:
			return result
		result = expanded
	raise ValueError("recursive manifest value: " + str(value))


# Expand optional host argument groups as complete argv words.
def arguments(words, values, groups):
	result = []
	# Groups contain only manifest data, including platform-specific linker flags.
	for word in words:
		if word in groups:
			result.extend(arguments(groups[word], values, groups))
		else:
			result.append(text(word, values))
	return result


# Capture the actual child status, streams, and inherited diagnostic descriptor identity.
def run(step, root, values, groups, environment):
	name = step["name"]
	output = root / "observed"
	output.mkdir(exist_ok=True)
	stdout = output / (name + ".stdout")
	stderr = output / (name + ".stderr")
	child_environment = {**environment, **{text(key, values): text(value, values)
		for key, value in step.get("environment", {}).items()}}
	command = arguments(step["argv"], values, groups)
	with stderr.open("wb") as errors:
		identity = os.fstat(errors.fileno())
		result = subprocess.run(command, cwd=root, env=child_environment,
			stdout=subprocess.PIPE, stderr=errors, timeout=step.get("timeout", 180))
	stdout.write_bytes(result.stdout)
	observed = {"argv": command, "status": result.returncode, "stdout": str(stdout), "stderr": str(stderr),
		"stderr_device": identity.st_dev, "stderr_inode": identity.st_ino}
	values.update({name + "_" + key: str(value) for key, value in observed.items() if key != "argv"})
	# Only setup and the Wove verifier require success; compiler outcomes remain raw observations.
	if step.get("require_success"):
		result.check_returncode()
	return observed


# Retain original filesystem identity, mode, and complete bytes before later phases can replace them.
def snapshot(step, root, values):
	directory = root / step["name"]
	directory.mkdir()
	observed = {}
	# Logical names keep the before/after evidence independent of absolute machine paths.
	for name, spelling in step["paths"].items():
		path = Path(text(spelling, values))
		present = path.exists()
		info = path.stat() if present else None
		identity = [str(info.st_dev), str(info.st_ino), str(info.st_mode)] if info else ["missing"]
		(directory / (name + ".stat")).write_bytes(b"".join(word.encode() + b"\0" for word in identity))
		(directory / (name + ".bytes")).write_bytes(path.read_bytes() if present else b"")
		observed[name] = {"path": str(path), "present": present, "identity": identity}
	return observed


# Interpret generic host actions; scenario decisions and compiler assertions belong to fixtures and Wove.
def steps(items, root, values, groups, environment, provided=()):
	receipts = []
	# All action selection and inputs come from the external manifest.
	for step in items:
		# Only explicitly supplied inputs replace their declared setup or case action.
		key = step.get("unless_provided")
		if key is not None and text(key, values) in provided:
			continue
		action = step["action"]
		if action == "run":
			receipts.append({"name": step["name"], **run(step, root, values, groups, environment)})
		elif action == "snapshot":
			receipts.append({"name": step["name"], "files": snapshot(step, root, values)})
		elif action == "symlink":
			Path(text(step["target"], values)).symlink_to(text(step["source"], values))
		elif action == "copy":
			shutil.copy2(text(step["source"], values), text(step["target"], values))
		elif action == "remove":
			# Repeated optional removals are host setup, not a compiler outcome.
			for path in step["paths"]:
				Path(text(path, values)).unlink(missing_ok=True)
		elif action == "write":
			data = (b"".join(word.encode() + b"\0" for word in arguments(step["words"], values, groups))
				if "words" in step else step["text"].encode())
			Path(text(step["path"], values)).write_bytes(data)
		elif action == "glob":
			paths = sorted(str(path.relative_to(root)) for path in root.glob(step["pattern"]))
			Path(text(step["path"], values)).write_bytes(b"".join(path.encode() + b"\0" for path in paths))
		else:
			raise ValueError("unknown host observation action: " + action)
	return receipts


# Build external observers and Wove verifiers, then execute each isolated manifest case.
def main():
	parser = argparse.ArgumentParser(description=__doc__)
	parser.add_argument("compiler", type=Path)
	parser.add_argument("manifest", type=Path)
	parser.add_argument("work", type=Path, nargs="?")
	parser.add_argument("--value", nargs=2, action="append", default=[])
	options = parser.parse_args()
	compiler = options.compiler.resolve()
	manifest = options.manifest.resolve()
	provided = dict(options.value)
	spec = json.loads("\n".join(line for line in manifest.read_text().splitlines() if not line.startswith("//")))
	clang = shutil.which(os.environ.get("CLANG", "clang"))
	if not clang:
		raise FileNotFoundError("native compiler executable is unavailable")
	host = spec["hosts"][sys.platform]
	keep = options.work.resolve() if options.work else None
	with TemporaryDirectory(prefix="wove-native-observations-") as temporary:
		work = (keep if keep else Path(temporary)).resolve()
		work.mkdir(parents=True, exist_ok=True)
		values = {"compiler": str(compiler), "clang": str(Path(clang).resolve()), "fixtures": str(manifest.parent),
			"work": str(work), "root": str(work), "harness_pid": str(os.getpid()), **host.get("values", {}), **spec.get("values", {}), **provided}
		groups = {**spec.get("groups", {}), **host.get("groups", {})}
		environment = {**os.environ, "CLANG": values["clang"]}
		# Explicit immutable inputs replace only their declared setup step; file existence never creates a cache hit.
		builds = steps(spec["builds"], work, values, groups, environment, provided)
		results = []
		# Case data is merged without interpreting widths, fault modes, capabilities, or expected outcomes.
		for case in spec["cases"]:
			root = work / case["name"]
			root.mkdir()
			case_values = {**values, "root": str(root), **spec["defaults"].get("values", {}), **case.get("values", {})}
			case_environment = {**environment, **{text(key, case_values): text(value, case_values)
				for key, value in {**spec["defaults"].get("environment", {}), **case.get("environment", {})}.items()}}
			# Copy literal fixtures before any measured child or interposition is launched.
			for target, source in spec["defaults"].get("files", {}).items():
				shutil.copy2(manifest.parent / source, root / target)
			for name in spec["defaults"].get("executable", []):
				(root / name).chmod(0o700)
			# Case-local argument groups override manifest and host groups without changing build setup.
			case_groups = {**groups, **case.get("groups", {})}
			observed = steps(spec["defaults"]["steps"], root, case_values, case_groups, case_environment, provided)
			record = {"name": case["name"], "values": case.get("values", {}), "observations": observed}
			(root / "receipt.json").write_text(json.dumps(record, indent=2) + "\n")
			results.append(record)
			print(case["name"], flush=True)
		(work / "results.json").write_text(json.dumps({"builds": builds, "cases": results}, indent=2) + "\n")


if __name__ == "__main__":
	main()
