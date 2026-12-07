
### Typed array call-result diagnostics (#2264)

Selected ordinary and resolved callable result failures retain closed type facts
at the original list/repeat value root. The existing projectors corroborate the
copied seed with the explicitly selected nonowning fixed layout and direct value
link, including deferred inline target-gate and completion paths. Reasons52/53,
Source24, whole-call spans and result-before-later-argument order are preserved.
No resolver, renderer, IR or type behavior changes. Exact paired CLI and graph
cases cover supported targets and retained count, arity, argument, target,
ownership, native and nominal failure boundaries.
