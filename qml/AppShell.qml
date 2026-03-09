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
    title: "Vikra Deep Cam"
    color: "#020910"

    property bool autoStartCamera: false
    property string streamTs: tsString()
    property int retryCount: 0
    property int maxRetries: 12

    QtObject {
        id: fallbackBackend

        property string streamUrl: "tcp://127.0.0.1:500"
        property string statusText: "Software streams webcam to GStreamer TCP port 500 automatically"
        property bool online: false
        property bool requestedRunning: false

        signal playRequested(string url)
        signal stopRequested()

        function startFeed() {
            requestedRunning = true
            statusText = "Connecting viewer to " + streamUrl
            playRequested(streamUrl)
        }

        function stopFeed() {
            requestedRunning = false
            online = false
            statusText = "Stream stopped"
            stopRequested()
        }

        function reportPlaybackState(playing, details) {
            online = playing
            statusText = details && details.length > 0 ? details : (playing ? "GStreamer port 500 stream live" : "Waiting for GStreamer port 500 stream")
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

    function startViewerPlayback(primaryUrl) {
        root.retryCount = 0
        root.backend.streamUrl = primaryUrl
        root.playCurrentSource()
    }

    function playCurrentSource() {
        retryTimer.stop()
        connectTimer.stop()
        player.stop()
        player.source = ""
        player.source = root.backend.streamUrl
        player.play()
        connectTimer.restart()
    }

    function retryViewer(reason) {
        retryTimer.stop()
        connectTimer.stop()

        if (!root.backend.requestedRunning) {
            return
        }

        if (root.retryCount < root.maxRetries) {
            root.retryCount += 1
            root.backend.reportPlaybackState(false, "Receiving video from port 500... (" + root.retryCount + "/" + root.maxRetries + ")")
            retryTimer.restart()
            return
        }

        root.backend.reportPlaybackState(false, reason && reason.length > 0 ? reason : "Viewer could not receive video from port 500")
    }

    Timer {
        interval: 80
        repeat: true
        running: true
        onTriggered: root.streamTs = root.tsString()
    }

    Timer {
        id: connectTimer
        interval: 6000
        repeat: false
        onTriggered: {
            if (!root.backend.online && root.backend.requestedRunning) {
                root.retryViewer("Timed out while waiting for video on port 500")
            }
        }
    }

    Timer {
        id: retryTimer
        interval: 1000
        repeat: false
        onTriggered: {
            if (!root.backend.online && root.backend.requestedRunning) {
                root.playCurrentSource()
            }
        }
    }

    MediaPlayer {
        id: player
        videoOutput: videoOutput

        onPlaybackStateChanged: {
            if (playbackState === MediaPlayer.PlayingState) {
                connectTimer.stop()
                retryTimer.stop()
                root.backend.reportPlaybackState(true, "GStreamer port 500 stream live")
            } else if (playbackState === MediaPlayer.StoppedState && root.backend.requestedRunning && !root.backend.online) {
                root.backend.reportPlaybackState(false, "Waiting for video from port 500...")
            }
        }

        onMediaStatusChanged: {
            if (mediaStatus === MediaPlayer.LoadingMedia || mediaStatus === MediaPlayer.BufferingMedia) {
                root.backend.reportPlaybackState(false, "Buffering video from port 500...")
            } else if (mediaStatus === MediaPlayer.InvalidMedia && root.backend.requestedRunning) {
                root.retryViewer("Invalid stream received from port 500")
            }
        }

        onErrorOccurred: function(error, errorString) {
            root.retryViewer(errorString || "Player error")
        }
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
                                    text: "GSTREAMER CAMERA TO TCP PORT 500 TO APP VIEWER"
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
                                    horizontalAlignment: Text.AlignHCenter
                                    wrapMode: Text.Wrap
                                    width: parent.width - 32
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true

                                Text {
                                    text: "VIEW URL - " + player.source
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
                                        text: "STREAM CONTROL"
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
                                        model: ["Instant", "3 sec", "5 sec", "10 sec"]
                                    }

                                    Button {
                                        text: "CAPTURE"
                                        Layout.fillWidth: true
                                        enabled: root.backend.online
                                        onClicked: {
                                            let ms = 0
                                            if (delayCombo.currentIndex === 1) ms = 3000
                                            if (delayCombo.currentIndex === 2) ms = 5000
                                            if (delayCombo.currentIndex === 3) ms = 10000
                                            if (ms > 0) {
                                                root.backend.reportPlaybackState(root.backend.online, "Snapshot capture in " + Math.round(ms / 1000) + " seconds")
                                            }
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
                                        text: "SOFTWARE MANAGES GSTREAMER CAMERA SEND + PORT 500 RECEIVE + LOW-LATENCY VIEWER"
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
                            id: telemetryCell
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
                                    text: telemetryCell.modelData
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
            const filePath = root.backend.nextSnapshotPath()
            const ok = result.saveToFile(filePath)
            root.backend.reportPlaybackState(root.backend.online, ok ? "Snapshot saved" : "Snapshot failed")
        })
    }

    Connections {
        target: root.backend

        function onPlayRequested(url) {
            root.startViewerPlayback(url)
        }

        function onStopRequested() {
            connectTimer.stop()
            retryTimer.stop()
            player.stop()
        }
    }

    Component.onCompleted: {
        if (root.autoStartCamera) {
            root.backend.startFeed()
        }
    }
}
