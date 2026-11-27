# KAI MCP server

An [MCP](https://modelcontextprotocol.io) server that lets an agent such as
Claude Code run Rho, Pi or Sigma code through the KAI Console and read back what it
printed.

It has one tool, `run_rho`. Each call writes the code to a temporary file and
runs `Console -n -l <language> <file>`, so every call starts from a fresh
Console with nothing left over from the last one.

```mermaid
sequenceDiagram
    participant A as Agent
    participant M as kai_mcp.py
    participant C as Console.exe
    A->>M: run_rho(code, language)
    M->>M: write snippet.rho / .pi / .sigma to a temp dir
    M->>C: Console -n -l rho snippet.rho
    C-->>M: stdout, stderr, exit code
    M-->>A: output, then stderr and exit code if any
```

## Requirements

- A built Console: `Bin/Console.exe` in this repository (see [Building](../../README.md#building)).
  Set `KAI_CONSOLE` to use a Console somewhere else.
- [uv](https://docs.astral.sh/uv/). The script declares its own dependency
  (`mcp>=2.3`) inline, so `uv run --script` installs it; there is nothing to
  set up by hand.

## Registering it

With Claude Code, from the repository root:

```bash
claude mcp add kai -- uv run --script Tools/KaiMcp/kai_mcp.py
```

Use an absolute path to the script if the server should work from any
directory, and add `--scope user` to register it for every project. To try
it without an agent, run it on stdio:

```bash
uv run --script Tools/KaiMcp/kai_mcp.py
```

## The `run_rho` tool

| Parameter | Default | Meaning |
|-----------|---------|---------|
| `code` | | Rho, Pi or Sigma source |
| `language` | `rho` | `rho`, `pi` or `sigma` |
| `timeout_seconds` | `10` | Kill the Console after this long and return `Timed out after Ns.` |
| `trace` | `0` | Console trace level, passed as `-t` |

The result is what the program printed, or `(no output)`. If the Console
wrote to stderr or exited non-zero, the result goes on with:

```
--- stderr ---
<stderr>
--- exit code N ---
```

Only printed values appear: the value of the last expression is not echoed
when the Console runs a file, so use `print(x)` in Rho or `print` in Pi.

## Examples

```rho
fun f(n)
    return n * 2
print(f(21))
```

```
42
```

A lexer or parser error gives a 1-based `line:column`, the source line and a
caret:

```rho
print("foo" + "bar')
```

```
(no output)
--- stderr ---
Error: 1:15: Unterminated string literal

print("foo" + "bar')
              ^
Error: Failed to execute: ...\snippet.rho
--- exit code 1 ---
```

A runtime error, such as using an undefined name, is reported the same way,
at the instruction that failed:

```rho
print(undefinedvar)
```

```
(no output)
--- stderr ---
Error: 1:7: CannotResolve: label=undefinedvar

print(undefinedvar)
      ^
Error: Failed to execute: ...\snippet.rho
--- exit code 1 ---
```

## Notes

- A Rho function must be defined before it is called: Rho binds the name when
  its `fun` statement runs. Sigma functions may come after their calls.
- Sigma is type-checked before it runs. A type error comes back on stderr as
  `Error: line:column: message`, one per error, and nothing runs:

  ```sigma
  y: int = "s"
  ```

  ```
  (no output)
  --- stderr ---
  Error: 1:10: cannot initialise 'y': expected int, got str
  ...
  ```
- The Console runs with the folder that holds it as its working directory, so
  it finds its DLLs on Windows.
- Each call is independent. Variables and functions do not carry over
  between calls; send everything a program needs in one `code`.
