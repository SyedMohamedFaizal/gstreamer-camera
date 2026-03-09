$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

$mediamtx = Join-Path $PSScriptRoot "tools\mediamtx\mediamtx.exe"
$mediamtxDir = Join-Path $PSScriptRoot "tools\mediamtx"

if (-not (Test-Path $mediamtx)) {
    Write-Error "mediamtx.exe was not found at $mediamtx"
}

Push-Location $mediamtxDir
try {
    & $mediamtx
}
finally {
    Pop-Location
}
