# Native record array helpers

Ordinary helpers borrow the existing array descriptor with its exact native element identity, access mode, count and backing. The scoped type-reader entry admits these helper formals while the original entry retains result and storage boundaries.

The project record case forwards mutable and shared views through two helper levels. A disjoint shared/mutable call is accepted. A range retains its offset and length; a Wove element store reaches the original caller slot. Native address witnesses require both forwarding directions to preserve the original record backing. Same-C-spelling record declarations retain separate nominal identities.

The Timeval case uses the canonical bundled type in both bundled and project bridge contexts. Direct native calls and helper-forwarded calls compare actual data, result and errno, including a real utimes failure under a guaranteed missing parent in the isolated test workspace. Both runtime cases use strict C17, O3, ASan and UBSan.

Rejected contracts cover wrong nominal elements in both access modes, primitive elements, immutable storage, shared writes/upgrades, ordered shared/mutable overlap, returned native views, stored views, callable aliases and function references. Existing ownership and transport classifiers remain independent of helper admission.
