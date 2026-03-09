@echo off
setlocal

cd /d "%~dp0"

set "MEDIAMTX=%~dp0tools\mediamtx\mediamtx.exe"
set "MEDIAMTX_DIR=%~dp0tools\mediamtx"

if not exist "%MEDIAMTX%" (
    echo mediamtx.exe was not found at:
    echo %MEDIAMTX%
    exit /b 1
)

pushd "%MEDIAMTX_DIR%"
"%MEDIAMTX%"
popd
