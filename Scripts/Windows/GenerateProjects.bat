@echo off

SET WORKSPACE_ROOT=%~dp0\..\..

REM Premake 5 (>= 5.0.0-beta2) is required; the vendored binary is 5.0.0-beta7.
REM Set PREMAKE5_BIN to use a different executable.
if not defined PREMAKE5_BIN SET "PREMAKE5_BIN=%WORKSPACE_ROOT%\Dependencies\premake5\bin\premake5.exe"

if not exist "%PREMAKE5_BIN%" (
    echo Premake 5 was not found at "%PREMAKE5_BIN%".>&2
    echo   Required version: ^>= 5.0.0-beta2 ^(vendored: 5.0.0-beta7^)>&2
    echo   Install Premake 5 or set PREMAKE5_BIN to a compatible executable.>&2
    exit /b 1
)

pushd "%WORKSPACE_ROOT%"

REM If no argument is provided, default to vs2022
if "%~1"=="" (
    echo No action specified. Defaulting to 'vs2022'.
    call "%PREMAKE5_BIN%" vs2022
) else (
    call "%PREMAKE5_BIN%" %*
)

SET RESULT=%errorlevel%

popd

exit /b %RESULT%
