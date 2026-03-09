#pragma once

#include <QObject>

class StreamBackend final : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString streamUrl READ streamUrl WRITE setStreamUrl NOTIFY streamUrlChanged)
  Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
  Q_PROPERTY(bool online READ online NOTIFY onlineChanged)
  Q_PROPERTY(bool requestedRunning READ requestedRunning NOTIFY requestedRunningChanged)
  Q_PROPERTY(bool cameraAvailable READ cameraAvailable NOTIFY cameraAvailableChanged)
  Q_PROPERTY(QString activeCameraName READ activeCameraName NOTIFY activeCameraNameChanged)
  Q_PROPERTY(QString gstCommand READ gstCommand WRITE setGstCommand NOTIFY gstCommandChanged)
  Q_PROPERTY(int restartToken READ restartToken NOTIFY restartTokenChanged)

public:
  explicit StreamBackend(QObject* parent = nullptr);

  QString streamUrl() const;
  void setStreamUrl(const QString& url);

  QString statusText() const;
  bool online() const;
  bool requestedRunning() const;
  bool cameraAvailable() const;
  QString activeCameraName() const;

  QString gstCommand() const;
  void setGstCommand(const QString& cmd);

  int restartToken() const;

  Q_INVOKABLE void startFeed();
  Q_INVOKABLE void stopFeed();
  Q_INVOKABLE void reportPlaybackState(bool playing, const QString& details);
  Q_INVOKABLE QString nextSnapshotPath() const;

signals:
  void streamUrlChanged();
  void statusTextChanged();
  void onlineChanged();
  void requestedRunningChanged();
  void cameraAvailableChanged();
  void activeCameraNameChanged();
  void gstCommandChanged();
  void restartTokenChanged();

  void startRequested();
  void stopRequested();

private:
  void setStatus(bool isOnline, const QString& text);
  void refreshCameraInfo();

  QString streamUrl_;
  QString statusText_;
  QString gstCommand_;
  QString activeCameraName_;

  bool online_ { false };
  bool cameraAvailable_ { false };
  bool requestedRunning_ { false };
  int restartToken_ { 0 };

};
