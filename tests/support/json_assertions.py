# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Compare manifest-owned JSON pointers, byte anchors and saved results without language analysis."""

# Select ordinary JSON pointers and wildcard children for manifest-owned assertions.
def select(value, pointer):
    values = [value]
    for token in pointer.split("/")[1:]:
        token = token.replace("~1", "/").replace("~0", "~")
        if token == "*":
            values = [child for parent in values for child in (parent.values() if isinstance(parent, dict) else parent)]
        else:
            values = [parent[int(token)] if isinstance(parent, list) else parent[token] for parent in values]
    return values


# Resolve explicit byte anchors and saved results as data, without interpreting Wove syntax.
def resolve(value, root, compiler, saved):
    if isinstance(value, str):
        return value.replace("{root}", str(root)).replace("{wovec}", compiler)
    if isinstance(value, list):
        return [resolve(item, root, compiler, saved) for item in value]
    if not isinstance(value, dict):
        return value
    if "concat" in value:
        return ''.join(str(resolve(item, root, compiler, saved)) for item in value["concat"])
    if "offset" in value:
        anchor = value["offset"]
        needle = resolve(anchor["needle"], root, compiler, saved).encode()
        edge = anchor.get("edge", "start")
        if edge not in {"start", "end"}:
            raise ValueError(f"unknown byte-anchor edge {edge}")
        source = (root / anchor["file"]).read_bytes()
        # Recipes can require an unambiguous staged byte anchor without language-specific parsing.
        if "count" in anchor:
            assert source.count(needle) == anchor["count"], anchor
        return (source.index(needle)
                + (len(needle) if edge == "end" else 0) + anchor.get("add", 0))
    if "size" in value:
        return (root / value["size"]).stat().st_size + value.get("add", 0)
    if "saved" in value:
        return select(saved[value["saved"]], value.get("pointer", ""))[0]
    return {key: resolve(item, root, compiler, saved) for key, item in value.items()}


# Apply only generic comparisons; query semantics and expected values stay in the manifest.
def check_json(value, checks, root, compiler, saved):
    for check in checks:
        actual = select(value, check["pointer"])
        for operation, raw in check.items():
            if operation == "pointer":
                continue
            expected = resolve(raw, root, compiler, saved)
            if operation == "equals":
                passed = actual == [expected]
            elif operation == "not_equals":
                passed = actual != [expected]
            elif operation == "length":
                passed = len(actual[0]) == expected
            elif operation == "contains":
                passed = expected in actual[0]
            elif operation == "not_contains":
                passed = expected not in actual[0]
            elif operation == "truthy":
                passed = bool(actual[0]) == expected
            elif operation == "any_contains":
                passed = any(expected in item for item in actual)
            elif operation == "any_equals":
                passed = expected in actual
            else:
                raise ValueError(f"unknown assertion {operation}")
            assert passed, (check, actual, expected)


