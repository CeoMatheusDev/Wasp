# Contributing to WaspEngine

Contributions are welcome, including bug reports, fixes, tests, documentation, performance investigations, and feature proposals.

## Before opening a pull request

1. Check existing issues and pull requests for related work.
2. Keep each change focused and explain its motivation.
3. Preserve module boundaries and public API conventions unless the change explicitly intends to revise them.
4. Build affected targets when the build environment permits.
5. Run relevant tests and manual checks. If a test cannot be run, state that clearly in the pull request.
6. Update documentation when behavior, build requirements, public APIs, or project formats change.
7. Include screenshots, logs, benchmark methodology, or reproduction steps when they materially help reviewers.

## Pull request workflow

1. Fork the repository.
2. Create a topic branch from `main`.
3. Implement and validate the change.
4. Open a pull request targeting `main`.
5. Describe the problem, solution, compatibility impact, and validation performed.

Do not bundle unrelated dependency upgrades, formatting changes, and feature work into one pull request.

## AI-assisted contributions

AI-assisted tools may be used. Contributors remain responsible for reviewing, understanding, testing, and verifying all submitted code. Disclose material AI assistance in the pull request description and do not submit generated changes that have not been reviewed.

## Coding conventions

Follow the style of the surrounding code when no explicit rule exists. The existing codebase uses these conventions:

- C++20 for engine code.
- UpperCamelCase for types and functions.
- lowerCamelCase for local variables and parameters, with the established `m_` member prefix where used.
- Tabs for indentation.
- Braces for control-flow scopes.
- Prefer small functions, early exits, composition, and explicit ownership.
- Prefer stack storage and fixed-size containers when the data size is fixed.
- Prefer `std::string_view`, `std::span`, and const references where their lifetime and semantics are appropriate.
- Use RAII and standard-library ownership types rather than unmanaged allocation.
- Avoid macros when a language feature such as `constexpr` is sufficient.
- Keep includes explicit and paths portable.
- Document public APIs and non-obvious invariants.

These guidelines are not permission to perform unrelated large-scale refactors. Match the local module's established patterns and keep changes reviewable.

## Build tooling

- Regenerate build projects with `./gen_proj.sh gmake` (Linux) or `.\gen_proj.bat vs2022` (Windows). Both require Premake 5 (`>= 5.0.0-beta2`; the vendored binary is `5.0.0-beta7`) and honour the `PREMAKE5_BIN` environment variable.
- Do not hand-edit the Premake-generated Makefiles. On Linux the generation script runs `Scripts/Linux/NormalizeMakefiles.py`, which sorts the generated file lists and per-file rules so regenerating does not produce ordering-only diffs. Run that script before committing if the Makefiles were generated on another machine.
- Add new source files to the tree and regenerate the projects, so the generated object lists stay in sync.

## Dependencies

Third-party updates must identify the upstream project, exact tag or commit, license, local patches, and compatibility impact. Update one dependency at a time where practical, and validate all affected targets. See [Dependencies/README.md](Dependencies/README.md).

## Tests and build limitations

The build integration in the current repository snapshot is being consolidated. If a clean build is blocked by missing Premake tooling or project glue, include the exact command and error in the pull request rather than claiming the change was tested.

## License

By submitting a contribution, you agree that it is distributed under the project's MIT License, subject to the applicable licenses and notices of third-party components. Preserve existing copyright and license notices.
