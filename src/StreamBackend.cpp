#include "StreamBackend.h"

#include <QCameraDevice>
#include <QDateTime>
#include <QDir>
#include <QMediaDevices>
#include <QStandardPaths>

StreamBackend::StreamBackend(QObject* parent)
    : QObject(parent),
      streamUrl_("Local camera"),
      statusText_("Checking camera...")
{
    refreshCameraInfo();
}

QString StreamBackend::streamUrl() const
{
    return streamUrl_;
}

void StreamBackend::setStreamUrl(const QString& url)
{
    if (url == streamUrl_) {
        return;
    }

    streamUrl_ = url;
    emit streamUrlChanged();
}

QString StreamBackend::statusText() const
{
    return statusText_;
}

bool StreamBackend::online() const
{
    return online_;
}

bool StreamBackend::requestedRunning() const
{
    return requestedRunning_;
}

bool StreamBackend::cameraAvailable() const
{
    return cameraAvailable_;
}

QString StreamBackend::activeCameraName() const
{
    return activeCameraName_;
}

QString StreamBackend::gstCommand() const
{
    return gstCommand_;
}

void StreamBackend::setGstCommand(const QString& cmd)
{
    if (gstCommand_ == cmd) {
        return;
    }

    gstCommand_ = cmd;
    emit gstCommandChanged();
}

int StreamBackend::restartToken() const
{
    return restartToken_;
}

void StreamBackend::startFeed()
{
    if (!requestedRunning_) {
        requestedRunning_ = true;
        emit requestedRunningChanged();
    }

    refreshCameraInfo();
    setStatus(false, cameraAvailable_ ? "Starting camera..." : "No camera detected");
    emit startRequested();
}

void StreamBackend::stopFeed()
{
    if (requestedRunning_) {
        requestedRunning_ = false;
        emit requestedRunningChanged();
    }

    setStatus(false, cameraAvailable_ ? "Camera stopped" : "No camera detected");
    emit stopRequested();
}

void StreamBackend::reportPlaybackState(bool playing, const QString& details)
{
    const QString nextText = details.trimmed().isEmpty()
        ? (playing ? QStringLiteral("Camera live") : QStringLiteral("Camera offline"))
        : details.trimmed();

    setStatus(playing, nextText);
}

QString StreamBackend::nextSnapshotPath() const
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);

    if (base.isEmpty()) {
        base = QDir::currentPath();
    }

    QDir dir(base + "/VikraCaptures");

    if (!dir.exists()) {
        dir.mkpath(".");
    }

    return dir.filePath(
        QString("vikra_capture_%1.png")
            .arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss")));
}

void StreamBackend::setStatus(bool isOnline, const QString& text)
{
    if (online_ != isOnline) {
        online_ = isOnline;
        emit onlineChanged();
    }

    if (statusText_ != text) {
        statusText_ = text;
        emit statusTextChanged();
    }
}

void StreamBackend::refreshCameraInfo()
{
    const QList<QCameraDevice> devices = QMediaDevices::videoInputs();
    const bool nextAvailable = !devices.isEmpty();
    const QString nextName = nextAvailable
        ? QMediaDevices::defaultVideoInput().description()
        : QStringLiteral("No camera found");
    const QString nextStreamLabel = nextAvailable
        ? nextName
        : QStringLiteral("No camera");

    if (cameraAvailable_ != nextAvailable) {
        cameraAvailable_ = nextAvailable;
        emit cameraAvailableChanged();
    }

    if (activeCameraName_ != nextName) {
        activeCameraName_ = nextName;
        emit activeCameraNameChanged();
    }

    if (streamUrl_ != nextStreamLabel) {
        streamUrl_ = nextStreamLabel;
        emit streamUrlChanged();
    }

    if (!requestedRunning_ && !online_) {
        setStatus(false, nextAvailable ? "Camera ready" : "No camera detected");
    } else if (requestedRunning_ && !nextAvailable) {
        setStatus(false, "No camera detected");
    }
}
