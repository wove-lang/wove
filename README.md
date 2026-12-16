<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# wove

Wove is an experimental programming language designed for coding agents.
Its compiler is written in Wove, emits C and uses Clang to build native programs.

- **Source code is a textual syntax tree.** Tagged forms describe declarations,
  expressions and control flow. Moves and borrows are explicit.
- **Code navigation.** `wovec inspect` reports declarations, references and
  callers as JSON. Use `@expect` to link a function to its tests and issues.
- **Diagnostics.** By default, the compiler reports errors as JSON Lines.
  Source diagnostics include a file and byte range. Use `--human` for terminal
  output.

[Quick reference](QUICK-REFERENCE.md) · [Language notes](docs/language-notes.md) · [VS Code extension](editors/vscode/)

## Try Wove

You’ll need Git, Python 3, Make and Clang. From the repository root,
build the compiler at `build/wovec`.

```sh
make
```

Make initializes `vendor/wove-lib` on first use and updates it to the revision
pinned by Wove after a pull. Run `make submodule` to do just that step.

Save this as `checks.wove` in the repository root. The test uses `exit` from
the C standard library to report a failure if doubling 21 gives the wrong answer.

```lisp
(module checks
    (use c-header "<stdlib.h>" (only exit))

    (fn twice (params (value i32)) (returns i32)
        (body (return (:add value value))))

    (fn twice_positive (params) (returns void)
        (@pragma (test))
        (body
            (if (:ne? (call twice 21i32) 42i32)
                (then (call exit 1i32))))))
```

```sh
build/wovec test checks.wove
build/wovec inspect function --name twice checks.wove
```

The first command runs the test. The second shows what the compiler knows
about `twice`, including its parameter and return types.

Change `42i32` to `41i32` and rerun the test to see it fail. Each test runs in
a separate process. Use `build/wovec test checks.wove --list` to list tests
without running them. Both commands select tests defined in the named file.
Add `--recursive` to include tests from imported modules.

The [quick start](QUICK-REFERENCE.md#quick-start) shows how to build and run
a standalone program.

## Development

- `make test` runs the compiler test suite.
- `make self-host` rebuilds the compiler with itself and compares the generated
  files. See [compiler stages](docs/compiler-stages.md) for the bootstrap process
  and how to select a different Clang executable.
- `make clean` removes `build/`, including generated C and caches. If you set
  `BUILD_DIR`, pass the same value to `make clean`.

## License

Choose either [MIT](LICENSE-MIT) or [Apache-2.0](LICENSE-APACHE).
