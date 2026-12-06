# Duplicate ordinary struct fields

Reason 64 (`struct.duplicate_field_declaration`) explains the completed ordinary
struct member-name conflict. Source 33 and the repeated field-name primary bytes
remain unchanged; the actual earlier field name is labeled in its defining file.

The native CLI manifest runs both formats for ten duplicate scenarios: adjacent,
nonadjacent and differently typed fields, a generic struct, an imported definition,
UTF-8/CRLF positions, body/unknown-type/module-initializer/extent precedence.
Six controls retain malformed-field, extra-type, unique unknown-type, enum-variant,
generic-parameter and duplicate-constructor-initializer contracts. The enum-variant
control has its separate reason 65 after the dependent enum declaration slice. Two accepted
programs build and return 42: distinct structs sharing a field spelling and a valid
two-field constructor.

The existing declaration/initializer CLI controls and field-declaration graph row
retain their error/primary bytes while gaining reason 64 and the earlier name.
The owned packet helper checks released source/path buffers, fallback namespaces,
foreign/late/unavailable evidence, warnings/argv, and exact versus short output.

The dependent enum slice reuses this packet helper for four reason-65 cases.
