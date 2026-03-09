#pragma once

#include <QImage>
#include <QMainWindow>
#include <QString>
#include <QStringList>

class QComboBox;
class QFrame;
class QLabel;
class QMediaPlayer;
class QProcess;
class QPushButton;
class QSlider;
class QTimer;
class QVideoWidget;
class QWidget;

class MainWindow final : public QMainWindow {
  Q_OBJECT

public:
  explicit MainWindow(QWidget* parent = nullptr);
  ~MainWindow() override;

private:
  void setupUi();
  void applyStyle();
  void setupConnections();
  void initializeStream();
  void buildRtspCandidates();
  void openCurrentRtspCandidate();
  void tryNextRtspCandidate(const QString& reason);
  void updateUtcClock();
  void updateStreamTimestamp();
  void setFeedState(bool running, const QString& info = QString());
  void refreshToggleButton(QPushButton* button, bool active);
  void scheduleReconnect();
  void startFeed();
  void stopFeed();
  void captureSnapshot();
  void captureSnapshotNow();
  QFrame* createControlCard(const QString& title, QWidget* content);

  QWidget* rootWidget_ { nullptr };

  QLabel* utcClockLabel_ { nullptr };
  QLabel* statusTextLabel_ { nullptr };
  QWidget* statusDot_ { nullptr };
  QLabel* liveBadgeLabel_ { nullptr };
  QLabel* streamMetaLeftLabel_ { nullptr };
  QLabel* streamMetaRightLabel_ { nullptr };

  QVideoWidget* videoWidget_ { nullptr };

  QPushButton* recButton_ { nullptr };
  QPushButton* stopButton_ { nullptr };

  QComboBox* delayCombo_ { nullptr };
  QPushButton* captureButton_ { nullptr };

  QPushButton* zoomOnButton_ { nullptr };
  QPushButton* zoomOffButton_ { nullptr };
  QSlider* zoomSlider_ { nullptr };
  QLabel* zoomValueLabel_ { nullptr };

  QPushButton* focusAutoButton_ { nullptr };
  QPushButton* focusManualButton_ { nullptr };
  QSlider* focusSlider_ { nullptr };
  QLabel* focusValueLabel_ { nullptr };

  QTimer* clockTimer_ { nullptr };
  QTimer* streamTimer_ { nullptr };
  QTimer* frameTimeoutTimer_ { nullptr };
  QTimer* reconnectTimer_ { nullptr };

  QMediaPlayer* player_ { nullptr };
  QProcess* gstProcess_ { nullptr };

  QString rtspUrl_;
  QString gstCommand_;
  QStringList rtspCandidates_;
  int rtspCandidateIndex_ { 0 };
  bool receivedFrameForCurrentCandidate_ { false };
  bool reconnectEnabled_ { false };

  QImage latestFrame_;
  bool hasFrame_ { false };
  bool feedActive_ { false };
  bool digitalZoomEnabled_ { true };
};
