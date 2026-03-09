# Vikra Deep Cam Desktop (Qt + QML + GStreamer Flow)

The desktop UI is a Qt/QML RTSP viewer. Your laptop camera is published into an RTSP stream by GStreamer, and the UI connects to that stream.

## Flow

When the compiled software starts, it is now intended to:

1. Start `MediaMTX` automatically.
2. Start the GStreamer webcam publisher automatically.
3. Connect the UI viewer to `http://127.0.0.1:8888/cam/index.m3u8` automatically.

The helper scripts remain in the repo for manual testing and troubleshooting.

Default publish URL:

- `rtsp://127.0.0.1:8554/cam`

Default viewer URL:

- `http://127.0.0.1:8888/cam/index.m3u8`

## Build

```powershell
C:\Qt\Tools\CMake_64\bin\cmake.exe -S . -B build\Desktop_Qt_6_10_1_MinGW_64_bit-Debug
C:\Qt\Tools\CMake_64\bin\cmake.exe --build build\Desktop_Qt_6_10_1_MinGW_64_bit-Debug --parallel
```

## Run From CMD

Terminal 1:

```cmd
cd /d "C:\Users\Faiza\OneDrive\Documents\Vikra deep cam"
start-mediamtx.cmd
```

Terminal 2:

```cmd
cd /d "C:\Users\Faiza\OneDrive\Documents\Vikra deep cam"
start-gstreamer-publisher.cmd
```

Terminal 3:

```cmd
cd /d "C:\Users\Faiza\OneDrive\Documents\Vikra deep cam"
start-camera-ui.cmd
```

## Run From PowerShell

Terminal 1:

```powershell
cd "C:\Users\Faiza\OneDrive\Documents\Vikra deep cam"
.\start-mediamtx.ps1
```

Terminal 2:

```powershell
cd "C:\Users\Faiza\OneDrive\Documents\Vikra deep cam"
.\start-gstreamer-publisher.ps1
```

Terminal 3:

```powershell
cd "C:\Users\Faiza\OneDrive\Documents\Vikra deep cam"
.\start-camera-ui.ps1
```

## Notes

- `Main.qml` now auto-starts the software flow for the compiled app.
- `run-ui.cmd` and `run-ui.ps1` are still useful for QML-only viewer checks.
- `start-camera-ui.cmd` and `start-camera-ui.ps1` are still useful for manual RTSP viewer checks.
- If you need custom paths, set `VIKRA_MEDIAMTX_PATH`, `VIKRA_GST_LAUNCH_PATH`, `VIKRA_PUBLISH_RTSP_URL`, or `VIKRA_VIEW_URL` before launching the compiled app.
