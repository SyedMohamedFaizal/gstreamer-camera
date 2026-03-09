$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

$qmlscene = "C:\Qt\6.10.1\mingw_64\bin\qmlscene.exe"

if (-not (Test-Path $qmlscene)) {
    Write-Error "qmlscene.exe was not found at $qmlscene"
}

& $qmlscene "qml\CameraStart.qml"
