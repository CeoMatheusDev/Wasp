#!/usr/bin/env python3
"""Check that every include path referenced by the build files exists.

The vendored SDKs (SDL3, Vulkan-Loader, glslang, PhysX) are built by the
Premake projects under ``premake/`` and by the per-dependency projects under
``Dependencies/``. Their ``includedirs`` are spelled ``dependdir .. "..."`` /
``premakedir .. "..."`` in the Lua files, and become ``-I`` flags in the
generated Makefiles. When a vendored dependency is updated, directories move
or disappear (PhysX 5.9.1, for example, uses ``include/foundation/unix``
where older releases used ``include/foundation/linux``), and a stale path
silently stops providing the headers it was supposed to provide — or fails
the build outright.

This script reports every referenced directory that does not exist:

* ``dependdir .. "<path>"`` / ``premakedir .. "<path>"`` in every
  ``premake5.lua`` of the workspace (root, ``Sources/``, ``premake/`` and the
  Wasp-owned projects in ``Dependencies/``), skipping glob patterns;
* ``-I<path>`` in the ``INCLUDES`` line of every tracked generated Makefile.

Run it after updating a vendored dependency (or after regenerating the
projects). It needs no compiler and exits non-zero when a path is missing.

Usage:
    Scripts/Linux/CheckPremakePaths.py [repository-root]
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

# Premake globals defined by the root premake5.lua.
BASE_DIRS = {
    "dependdir": "Dependencies",
    "premakedir": "premake",
}

# Projects whose premake5.lua is maintained by Wasp (upstream dependency
# trees keep their own build descriptions and are not scanned).
SCANNED_LUA_ROOTS = ("Sources", "premake", "Dependencies")

OWNED_DEPENDENCY_PROJECTS = {
    "Dependencies/ImGui-1.92.7/premake5.lua",
    "Dependencies/assimp-6.0.4/premake5.lua",
    "Dependencies/tinyxml2-7.0.1/premake5.lua",
    "Dependencies/tracy-0.11.1/premake5.lua",
    "Dependencies/lua-5.4.7/premake5.lua",
    "Dependencies/freetype-2.14.3/premake5.lua",
    "Dependencies/soloud-2020.02/premake5.lua",
    "Dependencies/stb_image-2.26/premake5.lua",
    "Dependencies/sol-3.5.0/premake5.lua",
    "premake5.lua",
}

DEPEND_PATH = re.compile(r'\b(dependdir|premakedir)\s*\.\.\s*"([^"]+)"')
MAKEFILE_INCLUDES = re.compile(r"^INCLUDES \+= (.*)$", re.MULTILINE)


def lua_files(root: Path) -> list[Path]:
    files: set[Path] = set()
    for name in SCANNED_LUA_ROOTS:
        directory = root / name
        if directory.is_dir():
            files.update(directory.rglob("premake5.lua"))
    for relative in OWNED_DEPENDENCY_PROJECTS:
        path = root / relative
        if path.is_file():
            files.add(path)
    return sorted(files)


def check_lua(root: Path, path: Path) -> list[str]:
    problems = []
    for match in DEPEND_PATH.finditer(path.read_text(errors="ignore")):
        base, relative = match.groups()
        if "*" in relative:
            continue  # File glob (``files { ... }``), not a directory.
        target = root / BASE_DIRS[base] / relative.rstrip("/")
        if not target.exists():
            problems.append(
                f"{path.relative_to(root)}: {base} .. \"{relative}\" -> "
                f"{target.relative_to(root)} does not exist"
            )
    return problems


def check_makefiles(root: Path) -> list[str]:
    problems = []
    for path in sorted(root.rglob("Makefile")):
        parts = path.relative_to(root).parts
        if parts and parts[0] == ".git":
            continue
        match = MAKEFILE_INCLUDES.search(path.read_text(errors="ignore"))
        if not match:
            continue
        for token in match.group(1).split():
            if not token.startswith("-I"):
                continue
            include = token[2:]
            if not include or "*" in include or "%" in include:
                continue
            target = (path.parent / include) if not Path(include).is_absolute() else Path(include)
            if not target.exists():
                problems.append(
                    f"{path.relative_to(root)}: -I{include} does not exist"
                )
    return problems


def main() -> int:
    root = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else Path(__file__).resolve().parents[2]

    problems: list[str] = []
    for lua in lua_files(root):
        # Upstream dependency trees only scanned for the Wasp-owned projects.
        if "Dependencies" in lua.relative_to(root).parts and lua not in (
            root / relative for relative in OWNED_DEPENDENCY_PROJECTS
        ):
            continue
        problems.extend(check_lua(root, lua))
    problems.extend(check_makefiles(root))

    if problems:
        print("Missing include directories referenced by the build files:")
        for problem in problems:
            print(f"  {problem}")
        return 1

    print("All Premake/Makefile include paths exist.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
