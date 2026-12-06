# Duplicate ordinary enum variant declarations

Reason 65 (`enum.duplicate_variant_declaration`) explains the existing ordinary
variant-name conflict in `register_nominal_type`. Source 33 and the repeated
name's byte span remain unchanged. The actual first member row supplies the
previous variant name and its original defining-file bytes; no interned layout
provider is used as provenance.

The 20 native CLI rows cover five duplicates in both formats: adjacent names,
nonadjacent differently typed payloads, an imported declaration, UTF-8/CRLF, and
duplicate-before-unknown-payload precedence. Four earlier-error controls retain
unsupported generic-enum syntax, extra payload operands, variant cfg metadata
and unique unknown payload types. Two accepted programs build and return 42:
a disabled duplicate declaration beside an active enum, and distinct nominal
enums sharing variant spellings with payload construction and matching.

Six existing CLI rows and two graph rows retain their original code/primary
bytes and gain the reason and actual earlier-name evidence. Duplicate match
cases (59), constructor payload arity (58), struct initializer fields (61),
local bindings (62), parameters (63) and struct declarations (64) stay separate.
C bridge member duplicates retain their existing contract. No enum syntax,
layout, payload, ordinal, nominal identity or match policy changes.

Four packet cases reuse the field packet construction and bounded-write helpers:
released source/path snapshots, wrong-code fallback, foreign previous evidence,
and unavailable source text. Both presentations share owned text. Only
non-warning Source 33 with a nonempty source primary accepts reasons 64/65;
stale unrelated facts are cleared and unavailable optional evidence is omitted.
