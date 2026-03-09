@echo off
setlocal

cd /d "%~dp0"

set "GST_LAUNCH=C:\gstreamer\1.0\msvc_x86_64\bin\gst-launch-1.0.exe"

if not exist "%GST_LAUNCH%" (
    echo gst-launch-1.0.exe was not found at:
    echo %GST_LAUNCH%
    exit /b 1
)

"%GST_LAUNCH%" ^
  mfvideosrc ^
  ! queue ^
  ! video/x-raw,framerate=30/1,width=640,height=480 ^
  ! videoconvert ^
  ! queue ^
  ! x264enc tune=zerolatency speed-preset=ultrafast bitrate=1500 key-int-max=30 ^
  ! rtspclientsink protocols=tcp location=rtsp://127.0.0.1:8554/cam
