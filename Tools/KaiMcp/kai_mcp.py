# /// script
# requires-python = ">=3.10"
# dependencies = ["mcp>=2.3"]
# ///
"""KAI MCP server: runs Rho, Pi or Sigma code through the KAI Console and returns the output.

Run:      uv run --script kai_mcp.py
Register: claude mcp add kai -- uv run --script <path>\\kai_mcp.py
"""

import os
import subprocess
import tempfile
from pathlib import Path
from typing import Literal

from mcp.server.mcpserver import MCPServer

DEFAULT_CONSOLE = Path(__file__).resolve().parents[2] / "Bin" / "Console.exe"
CONSOLE = Path(os.environ.get("KAI_CONSOLE", DEFAULT_CONSOLE))

mcp = MCPServer("kai")


@mcp.tool()
def run_rho(
    code: str,
    language: Literal["rho", "pi", "sigma"] = "rho",
    timeout_seconds: int = 10,
    trace: int = 0,
) -> str:
    """Run a KAI Rho, Pi or Sigma program and return what it printed.

    Rho is a Python-like, indentation-based language: `fun f(n)` defines a
    function, `print(x)` writes output. A Rho function must be defined
    before it is called. Pi is postfix and stack-based: `2 3 + print`.
    Sigma is Rho with static types: `x: int = 3`,
    `fun f(n: int) -> int`, `xs: List[int] = [1, 2]`; it is type-checked
    before it runs, and its functions may be called before their definition.
    Only printed values appear in the result; the value of the last
    expression is not echoed in script mode.
    Errors come back under `--- stderr ---` with a non-zero exit code, as
    `Error: line:column: message` (1-based) with the source line and a caret:
    lexer and parser errors, and runtime errors at the instruction that
    failed (e.g. `CannotResolve: label=x` for an undefined name, or
    `Division by zero`). Sigma type errors come back the same way, one per
    line, and the program does not run.
    """
    if not CONSOLE.exists():
        return f"KAI Console not found at {CONSOLE}. Build CppKAI or set KAI_CONSOLE."

    with tempfile.TemporaryDirectory() as tmp:
        script = Path(tmp) / f"snippet.{language}"
        script.write_text(code, encoding="utf-8")
        args = [str(CONSOLE), "-n", "-l", language]
        if trace:
            args += ["-t", str(trace)]
        args.append(str(script))
        try:
            proc = subprocess.run(
                args,
                cwd=CONSOLE.parent,  # so Console finds its DLLs
                stdin=subprocess.DEVNULL,
                capture_output=True,
                text=True,
                encoding="utf-8",
                errors="replace",
                timeout=timeout_seconds,
            )
        except subprocess.TimeoutExpired:
            return f"Timed out after {timeout_seconds}s."

    out = proc.stdout.strip()
    err = proc.stderr.strip()
    parts = [out or "(no output)"]
    if err:
        parts.append(f"--- stderr ---\n{err}")
    if proc.returncode != 0:
        parts.append(f"--- exit code {proc.returncode} ---")
    return "\n".join(parts)


if __name__ == "__main__":
    mcp.run()  # stdio transport
