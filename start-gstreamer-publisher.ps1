$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

$gstLaunch = "C:\gstreamer\1.0\msvc_x86_64\bin\gst-launch-1.0.exe"

if (-not (Test-Path $gstLaunch)) {
    Write-Error "gst-launch-1.0.exe was not found at $gstLaunch"
}

& $gstLaunch `
    mfvideosrc `
    ! queue `
    ! "video/x-raw,framerate=30/1,width=640,height=480" `
    ! videoconvert `
    ! queue `
    ! x264enc tune=zerolatency speed-preset=ultrafast bitrate=1500 key-int-max=30 `
    ! rtspclientsink protocols=tcp location=rtsp://127.0.0.1:8554/cam
