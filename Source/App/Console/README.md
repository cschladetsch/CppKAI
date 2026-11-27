# Console ![Console](/Images/Console.png)

The interactive REPL for KAI. It runs Pi, Rho and Sigma on one Executor and one shared stack, switches language on the fly, and talks to other consoles peer to peer.

```bash
./Bin/Console                    # interactive Pi (default)
./Bin/Console -l rho             # interactive Rho
./Bin/Console -l sigma           # interactive Sigma
./Bin/Console script.sigma       # run a script, then stay in the REPL; language from .pi, .rho or .sigma
./Bin/Console -n script.rho      # run a script and exit
./Bin/Console -t 2 script.rho    # with trace level 2
```

Options: `-l`/`--language pi|rho|sigma`, `-n`/`--non-interactive`, `-i`/`--interactive` (the default), `-t`/`--trace 0-5`, `--verbose`, `-v`/`--version`, `-h`/`--help`.

Built-in commands: `help`, `clear`, `exit`, `quit`, `pi`, `rho`, `sigma`, `history`, `stack`.

## Running a script

The whole file is translated as a program, so every line runs. A script that fails reports why on stderr and stops; `-n` then exits with code 1, which makes Console usable from scripts and tools such as the [KAI MCP server](../../../Tools/KaiMcp/README.md).

| Failure | What you see |
|---------|--------------|
| Lexer or parser error, Pi or Rho | `Error: line:column: message`, both 1-based, then the source line with a caret |
| Sigma type error | `Error: line:column: message`, one per error |
| Runtime error, Pi, Rho or Sigma | `Error: line:column: message` at the instruction that failed, then the source line with a caret, e.g. `CannotResolve: label=x` for an undefined name, or `Division by zero` |

```
$ ./Bin/Console -n bad.rho
Error: 1:15: Unterminated string literal

print("foo" + "bar')
              ^
Error: Failed to execute: bad.rho
```

A runtime error inside a function points at the line in the function body, wherever it was called from; in the REPL that can be an earlier input. Line numbers count every line of the file, comments and blank lines included. Sigma errors point at the Sigma source, not the Rho it compiles to: the line is exact, and the column is the failing name or operator where Sigma and the generated Rho agree, otherwise the start of the statement. Code in a `pi { }` block inside Rho has no recorded position, so its errors print the message alone.

Only what the program prints appears on stdout; the value of the last expression is not echoed when running a file.

Without `-n`, Console enters the REPL after the script. The REPL leaves at end of input as if `exit` was typed, so `Console script.rho < /dev/null` runs the script and exits, and piped lines run after the script before it exits. The exit code is 0 unless the script failed. At a terminal, Ctrl-D (Ctrl-Z then Enter on Windows) ends input the same way.

## How it is put together

The app is thin. The console itself is `CppKaiConsoleLib`; the app registers the CppKAI-only languages and checks with it, so neither CppKaiCore nor ConsoleLib depends on them.

```mermaid
flowchart LR
    MAIN["Main.cpp"] --> CON["kai::Console<br/>(CppKaiConsoleLib)"]
    MAIN -.->|"AddTranslator(Sigma, ..., σ)"| CON
    MAIN -.->|"AddSendCheck(PiNet)"| CON
    CON --> PI["Pi translator"]
    CON --> RHO["Rho translator"]
    CON --> SIG["SigmaTranslator"]
    PI & RHO & SIG --> EX([Executor])
    CON --> NET["Network<br/>/network, /connect, /@n"]
```

```mermaid
sequenceDiagram
    participant U as You
    participant C as Console
    participant T as Translator (π / ρ / σ)
    participant X as Executor
    U->>C: input line
    C->>C: history expansion, shell backticks (if enabled)
    C->>T: translate in the active language
    T->>X: Pi continuation
    X-->>C: data stack
    C-->>U: stack, top first, [0] on the bottom line
```

## Features

- **Languages**: Pi (`π`), Rho (`ρ`) and Sigma (`σ`); the prompt shows only the active symbol
- **Stack display**: the whole data stack after each command, top first, `[0]` at the bottom
- **History**: persisted in `~/.kai_history`; zsh-style expansion (`!!`, `!n`, `^old^new^`, word designators, modifiers)
- **Networking**: `/network start`, `/connect`, `/@<peer>`, `/broadcast`, `/peers`; see [Console Networking](../../../Doc/CONSOLE_NETWORKING.md)
- **PiNet**: `send` refuses a continuation that uses names it does not bind; see [PiNet](../../../Doc/PiNet.md)
- **Shell commands**: backticks, `$ cmd`, and `sh` mode. **Off by default**; build with `-DENABLE_SHELL_SYNTAX=ON`. Native Windows then routes commands through WSL2's bash
- **Colour**: strings and integers keep type cues; floats use the neutral value colour
- **Executor inspection**: machine-readable snapshots of every live Executor and its own Tree
- **Logging**: startup, tree snapshots, debugger actions and failures go through KAI's `Logger`

## Shell commands

With shell syntax enabled:

```
π `pwd
/home/user/project

π 10 `echo 5` +
[0]: 15

π 1 `echo 2` + 3 ==
[0]: true
```

## Other executables

With networking on, this target also builds:

| Executable | Purpose |
|------------|---------|
| `SimpleServer`, `SimpleClient` | Minimal Node examples |
| `ContinuationMigrationDemo` | Freeze a Pi workflow in one process, resume it in another; driven by `Scripts/network/run_continuation_migration_demo.sh` |

## Documentation

- [Console guide](../../../Doc/Console.md)
- [Console sources and feature docs](Source/README.md)
- [Console Networking](../../../Doc/CONSOLE_NETWORKING.md)
- [Console tests](../../../Test/Console/README.md) and [shell command tests](../../../Test/ShellCommandTests/README.md)
