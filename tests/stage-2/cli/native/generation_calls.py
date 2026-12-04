# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Bind trace assertions to the published generation's recorded native paths."""

import json
from pathlib import Path
import re

from artifacts import module_inventory


# Match the complete source/object inventory before exposing exact recorded path patterns.
def generation_patterns(manifest, calls):
    manifest = Path(manifest)
    module_inventory(manifest)
    inventory = json.loads(manifest.read_text())
    files = {row["name"]: row for row in inventory["files"]}
    compiled = {}
    # Native compilation must account for each declared input exactly once.
    for arguments in calls:
        if "-c" not in arguments or "-o" not in arguments:
            continue
        sources = [Path(word) for word in arguments if Path(word).name in inventory["sources"]]
        assert len(sources) == 1 and arguments.count("-o") == 1, arguments
        source = sources[0]
        obj = Path(arguments[arguments.index("-o") + 1])
        assert source.is_absolute() and source.name not in compiled, source
        assert obj.parent == source.parent and obj.name == files[source.name]["object"], (source, obj)
        assert arguments[arguments.index("-I") + 1] == str(source.parent), arguments
        compiled[source.name] = (source, obj)
    assert compiled.keys() == set(inventory["sources"]), compiled
    sources, objects = zip(*(compiled[name] for name in inventory["sources"]), strict=True)
    assert len({path.parent for path in sources}) == 1, sources
    links = [arguments for arguments in calls if "-o" in arguments and "-c" not in arguments]
    assert len(links) == 1, links
    names = {path.name for path in objects}
    assert [Path(word) for word in links[0] if Path(word).name in names] == list(objects), links
    return {name: "(?:" + "|".join(re.escape(json.dumps(str(path))[1:-1]) for path in paths) + ")"
        for name, paths in (("source", sources), ("object", objects))}
