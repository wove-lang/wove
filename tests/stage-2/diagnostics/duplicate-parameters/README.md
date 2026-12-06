# Duplicate ordinary function parameters

These fixtures cover the completed ordinary parameter-name conflict in
`read_parameters`. Source33 and the later name's primary byte interval remain
unchanged. Reason63 (`binding.duplicate_parameter`) names the repeated parameter,
labels its earlier declaration and suggests a different name for each parameter.

The native CLI manifest runs both JSON and human forms for eight rejecting
scenarios: adjacent/nonadjacent names, different valid types, generic and imported
functions, UTF-8/CRLF coordinates, and body-initializer/call-arity precedence.
Seven controls retain earlier type, arity, metadata or module-initializer errors,
and separate generic-parameter, native-signature and local-versus-parameter
collisions. Distinct functions and a valid generic function each build and return42.

`../duplicate_parameters.wove`, called by the existing packet test, checks owned
source/path snapshots after their original buffers are overwritten and released.
It also covers plain33, wrong code, foreign/late earlier locations, unavailable
snapshots, warning/argv namespaces, and exact versus one-byte-short output buffers.
