# Vikra Deep Cam Desktop (Qt + QML)

Frontend is in QML. Backend is C++ (`StreamBackend`) and pushes play/stop stream commands to frontend `MediaPlayer`.

## Architecture
- Backend (`src/StreamBackend.cpp`) controls stream URL, reconnect, optional GStreamer publisher process.
- Frontend (`qml/Main.qml`) renders layout and displays live video in `VideoOutput`.
- Transport: RTSP on localhost.

Default stream URL:
- `rtsp://127.0.0.1:8554/cam`

## Build
```powershell
C:\Qt\Tools\CMake_64\bin\cmake.exe -S . -B build\Desktop_Qt_6_10_1_MinGW_64_bit-Debug
C:\Qt\Tools\CMake_64\bin\cmake.exe --build build\Desktop_Qt_6_10_1_MinGW_64_bit-Debug --parallel
```

## Run (backend -> frontend flow)
```powershell
# 1) Start RTSP server
Start-Process -FilePath ".\tools\mediamtx\mediamtx.exe" -WorkingDirectory ".\tools\mediamtx"

# 2) Start webcam publisher
Start-Process -FilePath "C:\gstreamer\1.0\msvc_x86_64\bin\gst-launch-1.0.exe" -ArgumentList \
  "mfvideosrc","!","video/x-raw,framerate=30/1,width=640,height=480","!","videoconvert","!","x264enc","tune=zerolatency","speed-preset=ultrafast","bitrate=1500","key-int-max=30","!","rtspclientsink","location=rtsp://127.0.0.1:8554/cam"

# 3) Start app
$env:VIKRA_RTSP_URL='rtsp://127.0.0.1:8554/cam'
.\build\Desktop_Qt_6_10_1_MinGW_64_bit-Debug\VikraDeepCamDesktop.exe
```

Inside app: click `REC`.
