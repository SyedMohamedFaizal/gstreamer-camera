@echo off
setlocal

cd /d "%~dp0"

set "QMLSCENE=C:\Qt\6.10.1\mingw_64\bin\qmlscene.exe"

if not exist "%QMLSCENE%" (
    echo qmlscene.exe was not found at:
    echo %QMLSCENE%
    exit /b 1
)

"%QMLSCENE%" qml\CameraStart.qml
