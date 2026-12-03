# Copyright (c) 2026 wove contributors
# SPDX-License-Identifier: MIT OR Apache-2.0

"""Check shared expression allocations through the existing seed Wove reader."""

from dataclasses import dataclass
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "stage-1"))
from syntax import Form, SourceError, form, identifier, parse
from compiler import read_integer_literal, value_form


@dataclass(frozen=True)
class Declaration:
    name: str
    value: int
    line: int


# Read the allocation module using the normal Wove grammar and literal admission.
def declarations(path):
    module = form(parse(path.read_text()), "module")
    result = {}
    # Every numeric declaration belongs to this one explicit allocation surface.
    for node in module.operands:
        declaration = form(node, "let", 1)
        name, = declaration.names
        name = identifier(name)
        literal = value_form(declaration.operands[0])
        value = read_integer_literal(literal)
        # Other numeric fields and computed initializer expressions are not opcode declarations.
        if value.kind != "u32":
            raise ValueError(f"line {node.line}: {name} must declare a u32 literal")
        token, = literal.operands
        number = int(token.text, 16 if token.text.lower().startswith("0x") else 10)
        # A repeated name cannot silently replace an earlier allocation.
        if name in result:
            raise ValueError(f"line {node.line}: duplicate declaration {name}")
        result[name] = Declaration(name, number, node.line)
    return result


# Validate disjoint computed families and singleton tags without inspecting compiler execution.
def validate(path):
    declared = declarations(path)
    endpoints = {}
    tags = []
    # Family endpoints describe reserved intervals rather than additional opcodes.
    for name, row in declared.items():
        suffix = next((suffix for suffix in ("_base", "_limit") if name.endswith(suffix)), None)
        # An ordinary declaration allocates one shared-row value.
        if suffix is None:
            tags.append(row)
        else:
            endpoints.setdefault(name[:-len(suffix)], {})[suffix] = row
    families = []
    # Every computed family must state both exclusive boundaries in the authoritative module.
    for name, pair in endpoints.items():
        # Missing or reversed bounds cannot authorize another allocation in the gap.
        if set(pair) != {"_base", "_limit"}:
            raise ValueError(f"family {name} must declare both _base and _limit")
        start, end = pair["_base"].value, pair["_limit"].value
        # Empty intervals are invalid even if no current singleton happens to overlap them.
        if start >= end:
            raise ValueError(f"family {name} has invalid interval [{start}, {end})")
        families.append((start, end, name))
    families.sort()
    # Touching endpoints are intentional; only shared interior values conflict.
    for left, right in zip(families, families[1:]):
        # Sorted nonempty intervals expose every overlap at an adjacent pair.
        if right[0] < left[1]:
            raise ValueError(f"reserved families {left[2]} and {right[2]} overlap")
    occupied = {}
    # All declared singletons participate, including pending/gate and nonemitting identity rows.
    for row in tags:
        # Report both names so the original deferred/ordinary collision is immediately actionable.
        if row.value in occupied:
            raise ValueError(f"duplicate expression kind {row.value}: {occupied[row.value]} and {row.name}")
        occupied[row.value] = row.name
        # Decoder holes remain reserved instead of becoming accidental new standalone opcodes.
        for start, end, family in families:
            # The exclusive end may also be another family's base or an ordinary successor tag.
            if start <= row.value < end:
                raise ValueError(f"expression kind {row.name} = {row.value} overlaps reserved {family} [{start}, {end})")
    return len(tags), len(families)


# Keep the dedicated check runnable without building or invoking a compiler executable.
def main(path):
    # Keep syntax, literal and invariant failures focused on the selected declaration file.
    try:
        tags, families = validate(path)
    except (OSError, SourceError, ValueError) as error:
        print(f"expression-kind invariant: {path}: {error}", file=sys.stderr)
        return 1
    print(f"expression kinds: {tags} tags, {families} reserved families")
    return 0


# Run only the explicitly selected allocation source.
if __name__ == "__main__":
    raise SystemExit(main(Path(sys.argv[1])))
