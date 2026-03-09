#include "StreamBackend.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTimer>

namespace {

constexpr int kStreamPort = 500;
const QString kDefaultViewUrl = QStringLiteral("tcp://127.0.0.1:500");

QString firstExistingPath(const QStringList& candidates)
{
    for (const QString& candidate : candidates) {
        if (!candidate.isEmpty() && QFileInfo::exists(candidate)) {
            return QDir::toNativeSeparators(candidate);
        }
    }

    return {};
}

} // namespace

StreamBackend::StreamBackend(QObject* parent)
    : QObject(parent),
      streamUrl_(qEnvironmentVariable("VIKRA_VIEW_URL", kDefaultViewUrl)),
      statusText_("Opening software...")
{
    connect(&publisherProcess_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError) {
        if (requestedRunning_) {
            setStatus(false, QString("Could not start GStreamer sender on port %1").arg(kStreamPort));
        }
    });

    connect(&publisherProcess_, &QProcess::finished, this, [this](int, QProcess::ExitStatus) {
        if (requestedRunning_) {
            setStatus(false, QString("GStreamer sender stopped on port %1").arg(kStreamPort));
        }
    });
}

StreamBackend::~StreamBackend()
{
    stopPublisher();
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

void StreamBackend::startFeed()
{
    if (!requestedRunning_) {
        requestedRunning_ = true;
        emit requestedRunningChanged();
    }

    startPublisher();

    QTimer::singleShot(1800, this, [this] {
        if (!requestedRunning_) {
            return;
        }

        setStatus(false, QString("Connecting viewer to %1").arg(streamUrl_));
        emit playRequested(streamUrl_);
    });
}

void StreamBackend::stopFeed()
{
    if (requestedRunning_) {
        requestedRunning_ = false;
        emit requestedRunningChanged();
    }

    emit stopRequested();
    stopPublisher();
    setStatus(false, "Software stopped");
}

void StreamBackend::reportPlaybackState(bool playing, const QString& details)
{
    const QString nextText = details.trimmed().isEmpty()
        ? (playing ? QStringLiteral("Live feed online") : QStringLiteral("Waiting for live feed"))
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

void StreamBackend::startPublisher()
{
    const QString program = gstLaunchPath();
    if (program.isEmpty()) {
        requestedRunning_ = false;
        emit requestedRunningChanged();
        setStatus(false, "gst-launch-1.0.exe not found");
        return;
    }

    if (publisherProcess_.state() != QProcess::NotRunning) {
        setStatus(false, QString("GStreamer sender already running on port %1").arg(kStreamPort));
        return;
    }

    const QStringList arguments {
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
        "host=0.0.0.0",
        QString("port=%1").arg(kStreamPort),
        "sync=false",
        "sync-method=latest-keyframe",
        "recover-policy=keyframe"
    };

    publisherProcess_.setProgram(program);
    publisherProcess_.setArguments(arguments);
    publisherProcess_.setWorkingDirectory(QFileInfo(program).absolutePath());
    publisherProcess_.setProcessChannelMode(QProcess::MergedChannels);
    publisherProcess_.start();

    if (!publisherProcess_.waitForStarted(3000)) {
        requestedRunning_ = false;
        emit requestedRunningChanged();
        setStatus(false, QString("Failed to start GStreamer sender on port %1").arg(kStreamPort));
        return;
    }

    setStatus(false, QString("GStreamer camera sender started on port %1").arg(kStreamPort));
}

void StreamBackend::stopPublisher()
{
    if (publisherProcess_.state() != QProcess::NotRunning) {
        publisherProcess_.terminate();
        if (!publisherProcess_.waitForFinished(2000)) {
            publisherProcess_.kill();
            publisherProcess_.waitForFinished(1000);
        }
    }
}

QString StreamBackend::gstLaunchPath() const
{
    const QString envPath = qEnvironmentVariable("VIKRA_GST_LAUNCH_PATH");
    const QString gstRoot = qEnvironmentVariable("GSTREAMER_1_0_ROOT_MSVC_X86_64");

    return firstExistingPath({
        envPath,
        gstRoot.isEmpty() ? QString() : QDir(gstRoot).filePath("bin/gst-launch-1.0.exe"),
        "C:/gstreamer/1.0/msvc_x86_64/bin/gst-launch-1.0.exe"
    });
}
