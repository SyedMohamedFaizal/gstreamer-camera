#pragma once

#include <QObject>
#include <QProcess>

class StreamBackend final : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString streamUrl READ streamUrl WRITE setStreamUrl NOTIFY streamUrlChanged)
  Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
  Q_PROPERTY(bool online READ online NOTIFY onlineChanged)
  Q_PROPERTY(bool requestedRunning READ requestedRunning NOTIFY requestedRunningChanged)

public:
  explicit StreamBackend(QObject* parent = nullptr);
  ~StreamBackend() override;

  QString streamUrl() const;
  void setStreamUrl(const QString& url);

  QString statusText() const;
  bool online() const;
  bool requestedRunning() const;

  Q_INVOKABLE void startFeed();
  Q_INVOKABLE void stopFeed();
  Q_INVOKABLE void reportPlaybackState(bool playing, const QString& details);
  Q_INVOKABLE QString nextSnapshotPath() const;

signals:
  void streamUrlChanged();
  void statusTextChanged();
  void onlineChanged();
  void requestedRunningChanged();

  void playRequested(const QString& url);
  void stopRequested();

private:
  void setStatus(bool isOnline, const QString& text);
  void startPublisher();
  void stopPublisher();
  QString gstLaunchPath() const;

  QString streamUrl_;
  QString statusText_;

  bool online_ { false };
  bool requestedRunning_ { false };

  QProcess publisherProcess_;
};
