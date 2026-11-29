<!--
Copyright (c) 2026 wove contributors
SPDX-License-Identifier: MIT OR Apache-2.0
-->

# <strong>wove</strong>

<strong>wove</strong> is an experimental programming language designed for coding
agents. Its self-hosted compiler emits C.

- **A textual AST.** Tagged forms give agents a regular structure to read and edit.
- **Explicit ownership.** Moves and borrows make access visible. The compiler
  handles cleanup.
- **Expectations in the source.** `:expect` links code to tests and issues so agents
  can find what a change must preserve.
- **Structured diagnostics.** Errors include source spans in JSON by default.
  Use `--human` to read them in the terminal.

## Language

[Wove language reference](LANGUAGE.md)

License options are [MIT](LICENSE-MIT) and [Apache-2.0](LICENSE-APACHE).

### Run inline tests

Save this as `checks.wove`.

```wove
(module checks
    (fn allocation_smoke
        (:pragma (test))
        (params) (returns void)
        (body
            (let data (array:alloc u8 1i32))
            (let first (array:get data 0i32)))))
```

```sh
wovec test checks.wove
wovec test checks.wove --list
```

The command discovers tests in the entry and its reachable modules, including
test-only imports. It supplies its own entry point and runs each test in a
separate process. It reports the defining file and test name, continues after
a failed test, and returns a nonzero status if the build or any test fails.
Use `--list` to show the inventory without running test bodies. Both forms use
the selected build settings and remove their private build files.

## Development

Requires Python 3, Make, and Clang.

```sh
make
```

The compiler is `build/wovec`. Run `make test` for the test suite and
`make self-host` to verify the bootstrap chain.
Run `make clean` to remove `build/`, including retained C and caches.
For a dedicated alternate output directory, use `make clean BUILD_DIR=path`.

## VS Code

Build the [Wove extension](editors/vscode/) with `make vscode`.
Install `build/editors/vscode/wove-language.vsix` using **Extensions: Install
from VSIX...** in VS Code.
