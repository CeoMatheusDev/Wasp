#!/bin/bash

WORKSPACE_ROOT="$(dirname "$0")/../.."
NORMALIZER="$WORKSPACE_ROOT/Scripts/Linux/NormalizeMakefiles.py"

# If no argument is provided, default to gmake
if [ $# -eq 0 ]; then
    echo "No action specified. Defaulting to 'gmake'."
    set -- gmake
fi

PREMAKE5_BIN="${PREMAKE5_BIN:-$WORKSPACE_ROOT/Dependencies/premake5/bin/premake5}"

# The project files require Premake 5 (the vendored binary is 5.0.0-beta7).
PREMAKE5_MIN_VERSION="5.0.0-beta2"

# The vendored binary may target a newer glibc than the build host. Prefer a
# compatible Premake 5 binary when the bundled executable cannot start.
if ! "$PREMAKE5_BIN" --version > /dev/null 2>&1; then
    if command -v premake5 > /dev/null 2>&1; then
        PREMAKE5_BIN="$(command -v premake5)"
    else
        echo "Premake 5 could not be started." >&2
        echo "  Tried: $PREMAKE5_BIN" >&2
        echo "  Required version: >= $PREMAKE5_MIN_VERSION (vendored: 5.0.0-beta7)" >&2
        echo "  Install Premake 5 or set PREMAKE5_BIN to a compatible executable." >&2
        exit 1
    fi
fi

pushd "$WORKSPACE_ROOT" > /dev/null
"$PREMAKE5_BIN" "$@"
RESULT=$?
popd > /dev/null

# Premake expands the project globs in filesystem order, so regenerating the
# Makefiles used to rewrite every tracked Makefile with reordering-only
# changes. Normalise them to keep the generated output reproducible (see
# Scripts/Linux/NormalizeMakefiles.py). A missing Python 3 is not fatal: the
# generated Makefiles are still valid, only their ordering is not stable.
if [ "$RESULT" -eq 0 ]; then
    for ARG in "$@"; do
        case "$ARG" in
            gmake*)
                if command -v python3 > /dev/null 2>&1; then
                    python3 "$NORMALIZER"
                else
                    echo "Warning: python3 not found, generated Makefiles were not normalised." >&2
                fi
                break
                ;;
        esac
    done
fi

exit "$RESULT"
