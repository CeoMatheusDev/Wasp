#!/usr/bin/env python3
"""Validate the engine shader sources (no GPU or Vulkan SDK required).

Checks, for every ``*.wpfx``/``*.wpfxh`` under ``Resources/``:

* every ``#include "..."`` resolves. ``:Shaders/...`` paths are looked up in
  ``Resources/Engine`` and ``Resources/Editor``; other quoted paths are
  relative to the including file.
* every ``.wpfx`` declares a ``#shader vertex`` and a ``#shader fragment``
  stage (the markers the engine splits multi-stage sources on).

This only validates the source tree. GLSL itself is compiled in-engine with
glslang at load time, so shader *behavior* still needs a graphical run.

Usage: python3 Tests/Shaders/check_shaders.py [repo-root]
Exit code: 0 when everything resolves, 1 otherwise.
"""

import re
import sys
from pathlib import Path

INCLUDE_RE = re.compile(r'#include\s+"([^"]+)"')
SEARCH_ROOTS = ("Resources/Engine", "Resources/Editor")


def resolve_include(include: str, including_file: Path, repo_root: Path):
    if include.startswith(":"):
        relative = include[1:]
        for root in SEARCH_ROOTS:
            candidate = repo_root / root / relative
            if candidate.is_file():
                return candidate
        return None

    candidate = (including_file.parent / include).resolve()
    return candidate if candidate.is_file() else None


def main() -> int:
    script_dir = Path(__file__).resolve().parent
    repo_root = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else script_dir.parents[1]

    shader_files = sorted((repo_root / "Resources").rglob("*.wpfx")) + sorted(
        (repo_root / "Resources").rglob("*.wpfxh")
    )
    if not shader_files:
        print(f"error: no shader sources found under {repo_root / 'Resources'}", file=sys.stderr)
        return 1

    problems = []

    for shader_file in shader_files:
        text = shader_file.read_text(encoding="utf-8", errors="replace")
        shown = shader_file.relative_to(repo_root)

        if shader_file.suffix == ".wpfx":
            for stage in ("vertex", "fragment"):
                if f"#shader {stage}" not in text:
                    problems.append(f"{shown}: missing '#shader {stage}' stage marker")

        for include in INCLUDE_RE.findall(text):
            if resolve_include(include, shader_file, repo_root) is None:
                problems.append(f'{shown}: unresolved include "{include}"')

    if problems:
        print("Shader source check FAILED:")
        for problem in problems:
            print(f"  - {problem}")
        return 1

    print(f"Shader source check OK: {len(shader_files)} files, all includes resolve.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
