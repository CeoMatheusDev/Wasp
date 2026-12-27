#!/bin/bash

WORKSPACE_ROOT="$(dirname "$0")/../.."

# If no argument is provided, default to gmake
if [ $# -eq 0 ]; then
    echo "No action specified. Defaulting to 'gmake'."
    set -- gmake
fi

PREMAKE5_BIN="${PREMAKE5_BIN:-$WORKSPACE_ROOT/Dependencies/premake5/bin/premake5}"

# The vendored binary may target a newer glibc than the build host. Prefer a
# compatible Premake 5 binary when the bundled executable cannot start.
if ! "$PREMAKE5_BIN" --version > /dev/null 2>&1; then
    if command -v premake5 > /dev/null 2>&1; then
        PREMAKE5_BIN="$(command -v premake5)"
    else
        echo "Premake 5 could not be started. Set PREMAKE5_BIN to a compatible executable." >&2
        exit 1
    fi
fi

pushd "$WORKSPACE_ROOT" > /dev/null
"$PREMAKE5_BIN" "$@"
RESULT=$?
popd > /dev/null
exit "$RESULT"
