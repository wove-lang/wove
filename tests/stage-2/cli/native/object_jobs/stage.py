# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Observe submission and completed delivery in a fixture-local copy of the object driver."""

from pathlib import Path
import sys


# Require one actual production call site for each observation.
def replace_once(source, anchor, observed):
	if source.count(anchor) != 1:
		raise ValueError(f"expected a unique object job boundary {anchor!r}")
	return source.replace(anchor, observed)


# Keep the real pool, driver and process calls intact while observing the coordinator.
def stage(directory):
	fixtures = Path(__file__).parent
	directory.mkdir(parents=True, exist_ok=True)
	main = (fixtures / "main.wove").read_text()
	main = replace_once(main, "../../../../../stage-2/driver/bin/object_jobs.wove", "./object_jobs.wove")
	(directory / "main.wove").write_text(main.replace("../../../../../stage-2/", "../../../stage-2/"))
	# Keep embedded assets and declarations beside their staged root.
	for name in ("observe.h", "tool.py", "scenarios.jsonc"):
		(directory / name).write_bytes((fixtures / name).read_bytes())
	driver = Path("stage-2/driver/bin/object_jobs.wove").read_text()
	driver = replace_once(driver, "../native/reap.wove", "../../../stage-2/driver/native/reap.wove")
	bridge = '(use c-header "./observe.h" (only object_observer_submit object_observer_delivery))'
	driver = replace_once(driver, "(struct ObjectJob\n", bridge + "\n\t(struct ObjectJob\n")
	driver = replace_once(driver, "(move receipt).join", "(call object_observer_delivery (move receipt).join)")
	anchor = "(:set pids attempted.to-u32 pid)"
	driver = replace_once(driver, anchor, anchor + "\n\t\t\t\t\t\t\t(if pid.gtz? (then (call object_observer_submit)))")
	(directory / "object_jobs.wove").write_text(driver)


# The Make target owns the isolated graph under build.
if __name__ == "__main__":
	stage(Path(sys.argv[1]))
