$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

$qmlscene = "C:\Qt\6.10.1\mingw_64\bin\qmlscene.exe"
$gstLaunch = "C:\gstreamer\1.0\msvc_x86_64\bin\gst-launch-1.0.exe"
$logDir = Join-Path $PSScriptRoot "runtime-logs"

New-Item -ItemType Directory -Force -Path $logDir | Out-Null

if (-not (Test-Path $qmlscene)) {
    throw "qmlscene.exe was not found at $qmlscene"
}

if (-not (Test-Path $gstLaunch)) {
    throw "gst-launch-1.0.exe was not found at $gstLaunch"
}

$gstLaunchResolved = (Resolve-Path $gstLaunch).Path
$gstOut = Join-Path $logDir "gstreamer-port500.out.log"
$gstErr = Join-Path $logDir "gstreamer-port500.err.log"

Remove-Item $gstOut, $gstErr -ErrorAction SilentlyContinue

$existing = Get-CimInstance Win32_Process | Where-Object {
    $_.ExecutablePath -eq $gstLaunchResolved -and $_.CommandLine -match "tcpserversink" -and $_.CommandLine -match "port=500"
}

foreach ($proc in $existing) {
    try {
        Stop-Process -Id $proc.ProcessId -Force -ErrorAction Stop
    }
    catch {
    }
}

$gstArgs = @(
    "mfvideosrc",
    "!",
    "queue",
    "leaky=downstream",
    "max-size-buffers=2",
    "!",
    "video/x-raw,framerate=30/1,width=640,height=480",
    "!",
    "videoconvert",
    "!",
    "queue",
    "leaky=downstream",
    "max-size-buffers=2",
    "!",
    "x264enc",
    "tune=zerolatency",
    "speed-preset=ultrafast",
    "bitrate=1800",
    "key-int-max=30",
    "bframes=0",
    "!",
    "h264parse",
    "config-interval=-1",
    "!",
    "mpegtsmux",
    "alignment=7",
    "!",
    "tcpserversink",
    "host=127.0.0.1",
    "port=500",
    "sync=false",
    "sync-method=latest-keyframe",
    "recover-policy=keyframe"
)

$gstProcess = Start-Process -FilePath $gstLaunch `
    -ArgumentList $gstArgs `
    -RedirectStandardOutput $gstOut `
    -RedirectStandardError $gstErr `
    -PassThru

Start-Sleep -Seconds 2

if ($gstProcess.HasExited) {
    throw "GStreamer exited early. Check runtime-logs\\gstreamer-port500.err.log"
}

$env:QT_MEDIA_BACKEND = "ffmpeg"
$env:QT_FFMPEG_PROTOCOL_WHITELIST = "file,http,https,tcp,tls,udp,crypto"
$env:VIKRA_VIEW_URL = "tcp://127.0.0.1:500"
$env:VIKRA_GST_LAUNCH_PATH = $gstLaunchResolved

try {
    & $qmlscene "qml\Main.qml"
}
finally {
    if ($gstProcess -and -not $gstProcess.HasExited) {
        try {
            Stop-Process -Id $gstProcess.Id -Force -ErrorAction Stop
        }
        catch {
        }
    }
}
