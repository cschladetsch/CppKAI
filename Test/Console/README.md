# Console Tests

Tests for the KAI Console: commands, languages, history expansion and console networking.

```mermaid
flowchart LR
    G["TestConsole (gtest)"] --> C[Console]
    S["RunConsoleTests.sh"] --> BIN["Bin/Console"]
    P["TestConsoleZsh.py"] --> BIN
    I["InteractiveTests.txt"] -.->|by hand| BIN
```

## Files

| File | Kind | Built |
|------|------|-------|
| `ConsoleRegressionTests.cpp` | gtest | yes, in `TestConsole` |
| `ConsoleEndOfInputTests.cpp` | gtest | yes, in `TestConsole`; feeds the REPL through `Console::SetInput`, so it runs on every platform |
| `ConsoleRuntimeErrorTests.cpp` | gtest | yes, in `TestConsole` |
| `TestConsoleNetworking.cpp` | gtest | yes, in `TestConsole` |
| `TestAdvancedZshFeatures.cpp` | gtest | no, not in the CMake target |
| `RunConsoleTests.sh` | shell script against `Bin/Console` | |
| `TestConsoleZsh.py` | Python script against `Bin/Console` | |
| `InteractiveTests.txt`, `demo_zsh_features.txt` | manual cases | |

## Features covered

**History expansion**
- `!!`, `!n` (1-based), `!-n`, `!string`
- Word designators `:0`, `:^`, `:$`, `:*`, `:n`, `:n-m`, `:n*`, and combinations such as `!-3:4*`
- Expansion inside commands (`!! * 2`) and several references in one line (`!-2 + !-1`)
- Modifiers `:h`, `:t`, `:r`, `:e`, `:p`, `:u`, `:l`, `:q`, `:x` and substitutions `:s/old/new/`, `:gs/old/new/`

**Shell commands** (with `ENABLE_SHELL_SYNTAX=ON`)
- Backticks, embedded substitution, `$` prefix (which disables history expansion)

**End of input**
- `Console::Run()` returns at end of input, as if `exit` was typed: after running every line, after a last line with no newline, and inside an unclosed `{`
- Lines after `exit` do not run
- The tests run the REPL on a scratch `HOME`, so they never touch `~/.kai_history`

**Runtime error positions**
- Pi, Rho and Sigma runtime errors report `line:column`, the source line and a caret, at the instruction that failed
- Inside a function body, an `if` block, and a function defined in an earlier input
- Sigma positions are in the Sigma source, including a function hoisted above its call, with exact columns where Rho rewrites the statement (`x += xs[7]`, repeated operators, widening)
- Errors inside a `pi { }` block in Rho point at the Pi token
- `Map` works in a Console the test fixture did not set up (`ConsoleMapTests`)
- `1 0 /` in Pi raises `Division by zero` instead of being folded to 0
- A list or string index out of range, negative included, raises `Index out of range` at the `[` for reads and writes, in Rho and Sigma, and at Pi's `at`; so do a non-integer index and indexing a value that is not a list
- Line numbers in files count comments and blank lines
- After a runtime error the next input runs, and its own errors are reported: a run that throws leaves the Executor as it was before the run

**Languages and networking**
- Switching between `pi`, `rho` and `sigma`
- Console-to-console commands: `/network start`, `/connect`, `/@n`, `/broadcast`

**Expected behaviour**
- An expansion echoes the expanded command with a `=> ` prefix
- A missing history reference prints `No matching command in history`
- History is saved to `~/.kai_history`

## Running

```bash
cmake --build build --target TestConsole
./Bin/Test/TestConsole

cd Test/Console
./RunConsoleTests.sh
./TestConsoleZsh.py
```

## Adding tests

- gtest: add cases to `ConsoleRegressionTests.cpp` (or a new file listed in `CMakeLists.txt`)
- scripts: add `run_test` calls to `RunConsoleTests.sh`, or `self.test()` calls to `TestConsoleZsh.py`
- manual: add to `InteractiveTests.txt`

## See Also

- [Console](../../Source/App/Console/README.md)
- [Console feature docs](../../Source/App/Console/Source/README.md)
- [ZshQuickReference](../../Source/App/Console/Source/ZshQuickReference.md)
- [Shell command tests](../ShellCommandTests/README.md)
