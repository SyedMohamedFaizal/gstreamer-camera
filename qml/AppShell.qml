import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtMultimedia

ApplicationWindow {
    id: root
    visible: true
    width: 1680
    height: 960
    minimumWidth: 1280
    minimumHeight: 720
    visibility: Window.Maximized
    title: "Vikra Deep Cam Light"
    color: "#020910"

    property bool autoStartCamera: false
    property string streamTs: tsString()

    MediaDevices {
        id: mediaDevices
    }

    QtObject {
        id: fallbackBackend

        readonly property string activeCameraName: mediaDevices.defaultVideoInput.description || "No camera found"
        readonly property bool cameraAvailable: mediaDevices.videoInputs.length > 0

        property string streamUrl: activeCameraName
        property string statusText: cameraAvailable ? "Camera ready" : "No camera detected"
        property bool online: false
        property bool requestedRunning: false

        signal startRequested()
        signal stopRequested()

        function startFeed() {
            requestedRunning = true
            statusText = cameraAvailable ? "Starting camera..." : "No camera detected"
            startRequested()
        }

        function stopFeed() {
            requestedRunning = false
            online = false
            statusText = cameraAvailable ? "Camera stopped" : "No camera detected"
            stopRequested()
        }

        function reportPlaybackState(playing, details) {
            online = playing
            statusText = details && details.length > 0 ? details : (playing ? "Camera live" : "Camera stopped")
        }

        function nextSnapshotPath() {
            return "vikra_capture_" + Date.now() + ".png"
        }
    }

    readonly property var backend: (typeof streamBackend !== "undefined" && streamBackend) ? streamBackend : fallbackBackend

    function utcString() {
        const d = new Date()
        const hh = String(d.getUTCHours()).padStart(2, "0")
        const mm = String(d.getUTCMinutes()).padStart(2, "0")
        const ss = String(d.getUTCSeconds()).padStart(2, "0")
        return hh + ":" + mm + ":" + ss + " UTC"
    }

    function tsString() {
        const d = new Date()
        const y = d.getFullYear()
        const m = String(d.getMonth() + 1).padStart(2, "0")
        const day = String(d.getDate()).padStart(2, "0")
        const hh = String(d.getHours()).padStart(2, "0")
        const mm = String(d.getMinutes()).padStart(2, "0")
        const ss = String(d.getSeconds()).padStart(2, "0")
        const ms = String(d.getMilliseconds()).padStart(3, "0")
        return y + "-" + m + "-" + day + " " + hh + ":" + mm + ":" + ss + "." + ms
    }

    Timer {
        interval: 80
        repeat: true
        running: true
        onTriggered: root.streamTs = root.tsString()
    }

    Rectangle {
        anchors.fill: parent
        color: "#020910"

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 78
                color: "#021321"
                border.color: "#0a3a5a"
                border.width: 1

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 14

                    Rectangle {
                        Layout.preferredWidth: 420
                        Layout.fillHeight: true
                        color: "transparent"

                        Row {
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 10

                            Rectangle {
                                width: 46
                                height: 46
                                radius: 7
                                color: "#041c2d"
                                border.color: "#10496d"
                                border.width: 1

                                Text {
                                    anchors.centerIn: parent
                                    text: "V"
                                    color: "#00d7ff"
                                    font.pixelSize: 22
                                    font.bold: true
                                }
                            }

                            Column {
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: 2

                                Text {
                                    text: "VIKRA DEEP CAM"
                                    color: "#0cd4ff"
                                    font.pixelSize: 28
                                    font.bold: true
                                    font.letterSpacing: 3
                                }

                                Text {
                                    text: "UNDERWATER INSPECTION SYSTEM - DESKTOP CAMERA"
                                    color: "#4f7c9d"
                                    font.pixelSize: 11
                                    font.letterSpacing: 2
                                }
                            }
                        }
                    }

                    Item { Layout.fillWidth: true }

                    Text {
                        text: root.utcString()
                        color: "#07d3ff"
                        font.pixelSize: 35
                        font.bold: true
                        font.letterSpacing: 3
                        Layout.alignment: Qt.AlignVCenter
                    }

                    Item { Layout.fillWidth: true }

                    Rectangle {
                        Layout.preferredWidth: 180
                        Layout.preferredHeight: 40
                        radius: 6
                        color: "#062133"
                        border.color: "#123f60"
                        border.width: 1

                        Row {
                            anchors.centerIn: parent
                            spacing: 8

                            Rectangle {
                                width: 12
                                height: 12
                                radius: 6
                                color: root.backend.online ? "#00de84" : "#ff4b6a"
                            }

                            Text {
                                text: root.backend.online ? "ONLINE" : "OFFLINE"
                                color: root.backend.online ? "#9dffd0" : "#ff9caf"
                                font.pixelSize: 15
                                font.bold: true
                                font.letterSpacing: 2
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: "#020c18"

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 14

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        color: "#010a12"
                        border.color: "#083a58"
                        border.width: 1
                        radius: 8

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 8

                            Rectangle {
                                Layout.alignment: Qt.AlignHCenter
                                Layout.preferredWidth: 96
                                Layout.preferredHeight: 30
                                radius: 5
                                color: "#071624"
                                border.color: root.backend.online ? "#1ad2ff" : "#123f61"
                                border.width: 1

                                Text {
                                    anchors.centerIn: parent
                                    text: root.backend.online ? "LIVE" : "IDLE"
                                    color: "#f5fcff"
                                    font.pixelSize: 14
                                    font.bold: true
                                    font.letterSpacing: 2
                                }
                            }

                            Rectangle {
                                id: videoFrame
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                color: "black"
                                border.color: "#094267"
                                border.width: 1
                                radius: 7

                                VideoOutput {
                                    id: videoOutput
                                    anchors.fill: parent
                                    fillMode: VideoOutput.PreserveAspectCrop
                                }

                                Text {
                                    anchors.centerIn: parent
                                    visible: !root.backend.online
                                    text: root.backend.statusText
                                    color: "#5c88a8"
                                    font.pixelSize: 14
                                    font.letterSpacing: 1
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true

                                Text {
                                    text: "LOCAL CAMERA - " + root.backend.activeCameraName
                                    color: "#5c88a8"
                                    font.pixelSize: 11
                                    font.letterSpacing: 1
                                }

                                Item { Layout.fillWidth: true }

                                Text {
                                    text: root.streamTs
                                    color: "#5c88a8"
                                    font.pixelSize: 11
                                    font.letterSpacing: 1
                                }
                            }
                        }
                    }

                    Rectangle {
                        Layout.preferredWidth: 300
                        Layout.fillHeight: true
                        color: "transparent"

                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 10

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 102
                                color: "#071b2b"
                                border.color: "#0b3b5d"
                                border.width: 1
                                radius: 8

                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    spacing: 8

                                    Text {
                                        text: "RECORDING"
                                        color: "#09d4ff"
                                        font.pixelSize: 11
                                        font.bold: true
                                        font.letterSpacing: 4
                                    }

                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 8

                                        Button {
                                            text: "REC"
                                            Layout.fillWidth: true
                                            onClicked: root.backend.startFeed()
                                        }

                                        Button {
                                            text: "STOP"
                                            Layout.fillWidth: true
                                            onClicked: root.backend.stopFeed()
                                        }
                                    }
                                }
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 132
                                color: "#071b2b"
                                border.color: "#0b3b5d"
                                border.width: 1
                                radius: 8

                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    spacing: 8

                                    Text {
                                        text: "SNAPSHOT"
                                        color: "#09d4ff"
                                        font.pixelSize: 11
                                        font.bold: true
                                        font.letterSpacing: 4
                                    }

                                    ComboBox {
                                        id: delayCombo
                                        Layout.fillWidth: true
                                        model: ["Instant", "3 sec", "5 sec"]
                                    }

                                    Button {
                                        text: "CAPTURE"
                                        Layout.fillWidth: true
                                        enabled: root.backend.online
                                        onClicked: {
                                            let ms = 0
                                            if (delayCombo.currentIndex === 1) ms = 3000
                                            if (delayCombo.currentIndex === 2) ms = 5000
                                            snapTimer.interval = ms
                                            snapTimer.restart()
                                        }
                                    }
                                }
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 146
                                color: "#071b2b"
                                border.color: "#0b3b5d"
                                border.width: 1
                                radius: 8

                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    spacing: 8

                                    Text {
                                        text: "STATUS"
                                        color: "#09d4ff"
                                        font.pixelSize: 11
                                        font.bold: true
                                        font.letterSpacing: 4
                                    }

                                    Text {
                                        text: root.backend.statusText
                                        color: root.backend.online ? "#9dffd0" : "#ff9caf"
                                        font.pixelSize: 13
                                        font.bold: true
                                        wrapMode: Text.Wrap
                                        Layout.fillWidth: true
                                    }

                                    Text {
                                        text: root.backend.cameraAvailable ? "BACKEND CONTROL -> QML CAMERA PREVIEW" : "NO CAMERA DEVICE AVAILABLE"
                                        color: "#5c88a8"
                                        font.pixelSize: 10
                                        wrapMode: Text.Wrap
                                        Layout.fillWidth: true
                                    }
                                }
                            }

                            Item { Layout.fillHeight: true }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 154
                color: "#020d18"
                border.color: "#0a3a5a"
                border.width: 1

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 10

                    Repeater {
                        model: ["SYSTEM", "POWER", "ENVIRONMENT", "COMMS"]
                        delegate: Rectangle {
                            required property int index
                            required property string modelData

                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            color: "transparent"
                            border.color: index < 3 ? "#0a3a5a" : "transparent"
                            border.width: index < 3 ? 1 : 0

                            Column {
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 6

                                Text {
                                    text: modelData
                                    color: "#08d3ff"
                                    font.pixelSize: 11
                                    font.bold: true
                                    font.letterSpacing: 3
                                }

                                Repeater {
                                    model: ["CPU", "MEMORY", "STORAGE", "UPTIME"]
                                    delegate: Text {
                                        required property string modelData

                                        text: modelData + "                                --"
                                        color: "#527f9f"
                                        font.pixelSize: 11
                                        font.letterSpacing: 1
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    Timer {
        id: snapTimer
        repeat: false
        onTriggered: videoFrame.grabToImage(function(result) {
            result.saveToFile(root.backend.nextSnapshotPath())
        })
    }

    CaptureSession {
        camera: Camera {
            id: cam
            cameraDevice: mediaDevices.defaultVideoInput

            onActiveChanged: {
                if (active) {
                    root.backend.reportPlaybackState(true, "Camera live")
                } else if (root.backend.requestedRunning && root.backend.cameraAvailable) {
                    root.backend.reportPlaybackState(false, "Waiting for camera...")
                } else if (!root.backend.cameraAvailable) {
                    root.backend.reportPlaybackState(false, "No camera detected")
                } else {
                    root.backend.reportPlaybackState(false, "Camera stopped")
                }
            }

            onErrorOccurred: function(error, errorString) {
                root.backend.reportPlaybackState(false, errorString || "Camera error")
            }
        }
        videoOutput: videoOutput
    }

    Connections {
        target: root.backend

        function onStartRequested() {
            cam.start()
        }

        function onStopRequested() {
            cam.stop()
        }
    }

    Component.onCompleted: {
        if (root.autoStartCamera) {
            root.backend.startFeed()
        }
    }
}
