#include "MainWindow.h"

#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QFrame>
#include <QHBoxLayout>
#include <QImage>
#include <QKeySequence>
#include <QLabel>
#include <QMediaPlayer>
#include <QProcess>
#include <QPushButton>
#include <QShortcut>
#include <QSlider>
#include <QStandardPaths>
#include <QStyle>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>
#include <QVideoFrame>
#include <QVideoSink>
#include <QVideoWidget>
#include <QVBoxLayout>

namespace {

QString metricRow(const QString& label, const QString& value) {
  return QString("<span style='color:#4b7fa1;'>%1</span><span style='float:right; color:#d9f3ff;'>%2</span>")
      .arg(label, value);
}

QWidget* createTelemetryCard(const QString& title, const QStringList& rows, const bool rightBorder) {
  auto* card = new QFrame;
  card->setObjectName("telemetryCard");
  card->setProperty("rightBorder", rightBorder);

  auto* layout = new QVBoxLayout(card);
  layout->setContentsMargins(14, 8, 14, 8);
  layout->setSpacing(5);

  auto* titleLabel = new QLabel(title);
  titleLabel->setObjectName("telemetryTitle");
  layout->addWidget(titleLabel);

  for (const QString& row : rows) {
    auto* rowLabel = new QLabel(row);
    rowLabel->setObjectName("telemetryRow");
    rowLabel->setTextFormat(Qt::RichText);
    layout->addWidget(rowLabel);
  }

  layout->addStretch(1);
  return card;
}

QFrame* createCornerMark(const QString& objectName) {
  auto* corner = new QFrame;
  corner->setObjectName(objectName);
  corner->setFixedSize(24, 24);
  return corner;
}

QString rtspTcpUrl(const QString& rawUrl) {
  const QUrl parsed = QUrl::fromUserInput(rawUrl);
  if (!parsed.isValid() || parsed.scheme().toLower() != "rtsp") {
    return rawUrl;
  }

  QUrl url = parsed;
  QUrlQuery query(url);
  if (!query.hasQueryItem("rtsp_transport")) {
    query.addQueryItem("rtsp_transport", "tcp");
    url.setQuery(query);
  }
  return url.toString();
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
  setupUi();
  applyStyle();
  setupConnections();
  initializeStream();

  clockTimer_ = new QTimer(this);
  clockTimer_->setInterval(1000);
  connect(clockTimer_, &QTimer::timeout, this, &MainWindow::updateUtcClock);
  clockTimer_->start();
  updateUtcClock();

  streamTimer_ = new QTimer(this);
  streamTimer_->setInterval(75);
  connect(streamTimer_, &QTimer::timeout, this, &MainWindow::updateStreamTimestamp);
  streamTimer_->start();
  updateStreamTimestamp();

  setFeedState(false, "initializing");
  QTimer::singleShot(120, this, &MainWindow::startFeed);
}

MainWindow::~MainWindow() {
  stopFeed();
}

void MainWindow::setupUi() {
  resize(1680, 960);
  setMinimumSize(1400, 800);
  setWindowTitle("Vikra Deep Cam");

  rootWidget_ = new QWidget;
  rootWidget_->setObjectName("rootWindow");
  setCentralWidget(rootWidget_);

  auto* rootLayout = new QVBoxLayout(rootWidget_);
  rootLayout->setContentsMargins(0, 0, 0, 0);
  rootLayout->setSpacing(0);

  auto* header = new QFrame;
  header->setObjectName("headerBar");
  header->setFixedHeight(78);

  auto* headerLayout = new QHBoxLayout(header);
  headerLayout->setContentsMargins(22, 8, 22, 8);
  headerLayout->setSpacing(20);

  auto* brandWrap = new QWidget;
  auto* brandLayout = new QHBoxLayout(brandWrap);
  brandLayout->setContentsMargins(0, 0, 0, 0);
  brandLayout->setSpacing(12);

  auto* logo = new QFrame;
  logo->setObjectName("logoBadge");
  logo->setFixedSize(52, 52);

  auto* logoGlyph = new QLabel("V");
  logoGlyph->setObjectName("logoGlyph");
  logoGlyph->setAlignment(Qt::AlignCenter);

  auto* logoLayout = new QVBoxLayout(logo);
  logoLayout->setContentsMargins(0, 0, 0, 0);
  logoLayout->addWidget(logoGlyph);

  auto* brandTextWrap = new QWidget;
  auto* brandTextLayout = new QVBoxLayout(brandTextWrap);
  brandTextLayout->setContentsMargins(0, 0, 0, 0);
  brandTextLayout->setSpacing(1);

  auto* brandTitle = new QLabel("VIKRA DEEP CAM");
  brandTitle->setObjectName("brandTitle");

  auto* subtitle = new QLabel("UNDERWATER INSPECTION SYSTEM · V3.0");
  subtitle->setObjectName("brandSubtitle");

  brandTextLayout->addWidget(brandTitle);
  brandTextLayout->addWidget(subtitle);

  brandLayout->addWidget(logo);
  brandLayout->addWidget(brandTextWrap, 1);

  utcClockLabel_ = new QLabel("--:--:-- UTC");
  utcClockLabel_->setObjectName("utcClock");
  utcClockLabel_->setAlignment(Qt::AlignCenter);

  auto* statusWrap = new QFrame;
  statusWrap->setObjectName("statusWrap");
  auto* statusLayout = new QHBoxLayout(statusWrap);
  statusLayout->setContentsMargins(10, 6, 10, 6);
  statusLayout->setSpacing(8);

  statusDot_ = new QFrame;
  statusDot_->setObjectName("statusDot");
  statusDot_->setFixedSize(12, 12);
  statusDot_->setProperty("online", false);

  statusTextLabel_ = new QLabel("OFFLINE");
  statusTextLabel_->setObjectName("statusText");
  statusTextLabel_->setProperty("online", false);

  statusLayout->addWidget(statusDot_);
  statusLayout->addWidget(statusTextLabel_);

  headerLayout->addWidget(brandWrap, 5);
  headerLayout->addWidget(utcClockLabel_, 2);
  headerLayout->addWidget(statusWrap, 1, Qt::AlignRight);

  rootLayout->addWidget(header);

  auto* content = new QWidget;
  content->setObjectName("mainContent");
  auto* contentLayout = new QHBoxLayout(content);
  contentLayout->setContentsMargins(16, 14, 16, 14);
  contentLayout->setSpacing(14);

  auto* videoShell = new QFrame;
  videoShell->setObjectName("videoShell");
  auto* videoShellLayout = new QVBoxLayout(videoShell);
  videoShellLayout->setContentsMargins(10, 10, 10, 8);
  videoShellLayout->setSpacing(8);

  liveBadgeLabel_ = new QLabel("● LIVE");
  liveBadgeLabel_->setObjectName("liveBadge");
  liveBadgeLabel_->setAlignment(Qt::AlignCenter);
  liveBadgeLabel_->setFixedWidth(90);
  liveBadgeLabel_->setProperty("online", false);

  auto* liveBadgeRow = new QHBoxLayout;
  liveBadgeRow->addStretch(1);
  liveBadgeRow->addWidget(liveBadgeLabel_);
  liveBadgeRow->addStretch(1);

  auto* viewportFrame = new QFrame;
  viewportFrame->setObjectName("videoViewport");
  auto* viewportLayout = new QVBoxLayout(viewportFrame);
  viewportLayout->setContentsMargins(12, 10, 12, 8);
  viewportLayout->setSpacing(6);

  auto* cornerRow = new QHBoxLayout;
  cornerRow->setContentsMargins(0, 0, 0, 0);
  cornerRow->setSpacing(0);
  cornerRow->addWidget(createCornerMark("cornerLeft"), 0, Qt::AlignLeft | Qt::AlignTop);
  cornerRow->addStretch(1);
  cornerRow->addWidget(createCornerMark("cornerRight"), 0, Qt::AlignRight | Qt::AlignTop);

  videoWidget_ = new QVideoWidget;
  videoWidget_->setObjectName("videoFeed");
  videoWidget_->setMinimumHeight(480);
  videoWidget_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

  auto* metaRow = new QHBoxLayout;
  metaRow->setContentsMargins(0, 0, 0, 0);

  streamMetaLeftLabel_ = new QLabel("H.264 · RTSP · LOCALHOST");
  streamMetaLeftLabel_->setObjectName("streamMeta");

  streamMetaRightLabel_ = new QLabel("---- -- --:--:--.---");
  streamMetaRightLabel_->setObjectName("streamMeta");
  streamMetaRightLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

  metaRow->addWidget(streamMetaLeftLabel_);
  metaRow->addWidget(streamMetaRightLabel_, 1);

  viewportLayout->addLayout(cornerRow);
  viewportLayout->addWidget(videoWidget_, 1);
  viewportLayout->addLayout(metaRow);

  videoShellLayout->addLayout(liveBadgeRow);
  videoShellLayout->addWidget(viewportFrame, 1);

  auto* rightPanel = new QWidget;
  rightPanel->setObjectName("rightPanel");
  rightPanel->setFixedWidth(300);
  auto* rightLayout = new QVBoxLayout(rightPanel);
  rightLayout->setContentsMargins(0, 0, 0, 0);
  rightLayout->setSpacing(10);

  auto* recordingContent = new QWidget;
  auto* recordingLayout = new QHBoxLayout(recordingContent);
  recordingLayout->setContentsMargins(0, 0, 0, 0);
  recordingLayout->setSpacing(8);

  recButton_ = new QPushButton("• REC");
  recButton_->setObjectName("btnPrimary");

  stopButton_ = new QPushButton("■ STOP");
  stopButton_->setObjectName("btnDanger");

  recordingLayout->addWidget(recButton_);
  recordingLayout->addWidget(stopButton_);
  rightLayout->addWidget(createControlCard("RECORDING", recordingContent));

  auto* snapshotContent = new QWidget;
  auto* snapshotLayout = new QVBoxLayout(snapshotContent);
  snapshotLayout->setContentsMargins(0, 0, 0, 0);
  snapshotLayout->setSpacing(8);

  auto* delayLabel = new QLabel("DELAY");
  delayLabel->setObjectName("fieldLabel");

  delayCombo_ = new QComboBox;
  delayCombo_->addItems({"Instant", "3 sec", "5 sec"});

  captureButton_ = new QPushButton("◰ CAPTURE");
  captureButton_->setObjectName("btnGhost");

  snapshotLayout->addWidget(delayLabel);
  snapshotLayout->addWidget(delayCombo_);
  snapshotLayout->addWidget(captureButton_);
  rightLayout->addWidget(createControlCard("SNAPSHOT", snapshotContent));

  auto* zoomContent = new QWidget;
  auto* zoomLayout = new QVBoxLayout(zoomContent);
  zoomLayout->setContentsMargins(0, 0, 0, 0);
  zoomLayout->setSpacing(8);

  auto* zoomButtonsRow = new QHBoxLayout;
  zoomButtonsRow->setContentsMargins(0, 0, 0, 0);
  zoomButtonsRow->setSpacing(8);

  zoomOnButton_ = new QPushButton("DIGITAL ON");
  zoomOnButton_->setObjectName("btnGhost");
  zoomOffButton_ = new QPushButton("DIGITAL OFF");
  zoomOffButton_->setObjectName("btnGhost");

  zoomButtonsRow->addWidget(zoomOnButton_);
  zoomButtonsRow->addWidget(zoomOffButton_);

  auto* zoomLabel = new QLabel("POSITION");
  zoomLabel->setObjectName("fieldLabel");

  auto* zoomSliderRow = new QHBoxLayout;
  zoomSliderRow->setContentsMargins(0, 0, 0, 0);
  zoomSliderRow->setSpacing(8);

  zoomSlider_ = new QSlider(Qt::Horizontal);
  zoomSlider_->setRange(0, 100);
  zoomSlider_->setValue(0);

  zoomValueLabel_ = new QLabel("0%");
  zoomValueLabel_->setObjectName("valueLabel");

  zoomSliderRow->addWidget(zoomSlider_, 1);
  zoomSliderRow->addWidget(zoomValueLabel_);

  zoomLayout->addLayout(zoomButtonsRow);
  zoomLayout->addWidget(zoomLabel);
  zoomLayout->addLayout(zoomSliderRow);
  rightLayout->addWidget(createControlCard("ZOOM", zoomContent));

  auto* focusContent = new QWidget;
  auto* focusLayout = new QVBoxLayout(focusContent);
  focusLayout->setContentsMargins(0, 0, 0, 0);
  focusLayout->setSpacing(8);

  auto* focusButtonsRow = new QHBoxLayout;
  focusButtonsRow->setContentsMargins(0, 0, 0, 0);
  focusButtonsRow->setSpacing(8);

  focusAutoButton_ = new QPushButton("AUTO");
  focusAutoButton_->setObjectName("btnGhost");
  focusManualButton_ = new QPushButton("MANUAL");
  focusManualButton_->setObjectName("btnGhost");

  focusButtonsRow->addWidget(focusAutoButton_);
  focusButtonsRow->addWidget(focusManualButton_);

  auto* focusLabel = new QLabel("POSITION");
  focusLabel->setObjectName("fieldLabel");

  auto* focusSliderRow = new QHBoxLayout;
  focusSliderRow->setContentsMargins(0, 0, 0, 0);
  focusSliderRow->setSpacing(8);

  focusSlider_ = new QSlider(Qt::Horizontal);
  focusSlider_->setRange(0, 100);
  focusSlider_->setValue(0);

  focusValueLabel_ = new QLabel("0%");
  focusValueLabel_->setObjectName("valueLabel");

  focusSliderRow->addWidget(focusSlider_, 1);
  focusSliderRow->addWidget(focusValueLabel_);

  focusLayout->addLayout(focusButtonsRow);
  focusLayout->addWidget(focusLabel);
  focusLayout->addLayout(focusSliderRow);
  rightLayout->addWidget(createControlCard("FOCUS", focusContent));

  rightLayout->addStretch(1);

  contentLayout->addWidget(videoShell, 1);
  contentLayout->addWidget(rightPanel);

  rootLayout->addWidget(content, 1);

  auto* telemetryBar = new QFrame;
  telemetryBar->setObjectName("telemetryBar");
  telemetryBar->setFixedHeight(162);

  auto* telemetryLayout = new QHBoxLayout(telemetryBar);
  telemetryLayout->setContentsMargins(12, 8, 12, 8);
  telemetryLayout->setSpacing(0);

  telemetryLayout->addWidget(createTelemetryCard(
      "◌ SYSTEM",
      {
          metricRow("CPU", "--%"),
          metricRow("MEMORY", "--%"),
          metricRow("STORAGE", "--%"),
          metricRow("UPTIME", "--")
      },
      true));

  telemetryLayout->addWidget(createTelemetryCard(
      "⚡ POWER",
      {
          metricRow("BATTERY", "--"),
          metricRow("VOLTAGE", "--"),
          metricRow("CURRENT", "--"),
          metricRow("POWER", "--")
      },
      true));

  telemetryLayout->addWidget(createTelemetryCard(
      "◉ ENVIRONMENT",
      {
          metricRow("DEPTH", "--"),
          metricRow("PRESSURE", "--"),
          metricRow("TEMP", "--"),
          metricRow("HEADING", "--")
      },
      true));

  telemetryLayout->addWidget(createTelemetryCard(
      "◇ COMMS",
      {
          metricRow("SIGNAL", "--"),
          metricRow("LATENCY", "--"),
          metricRow("PKT LOSS", "--")
      },
      false));

  rootLayout->addWidget(telemetryBar);

  refreshToggleButton(zoomOnButton_, true);
  refreshToggleButton(zoomOffButton_, false);
  refreshToggleButton(focusAutoButton_, true);
  refreshToggleButton(focusManualButton_, false);
  focusSlider_->setEnabled(false);
}

void MainWindow::applyStyle() {
  const QString qss = QStringLiteral(R"(
* {
  font-family: "Bahnschrift SemiCondensed", "Consolas", "Segoe UI";
  color: #d9f3ff;
}

QMainWindow,
#rootWindow {
  background-color: #020910;
}

#headerBar {
  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #021321, stop:1 #03101c);
  border-top: 1px solid #092d47;
  border-bottom: 1px solid #0a3a5a;
}

#logoBadge {
  border: 1px solid #10496d;
  border-radius: 8px;
  background-color: rgba(3, 24, 38, 0.95);
}

#logoGlyph {
  color: #00d7ff;
  font-size: 25px;
  font-weight: 700;
  letter-spacing: 2px;
}

#brandTitle {
  color: #0cd4ff;
  font-size: 16px;
  font-weight: 700;
  letter-spacing: 4px;
}

#brandSubtitle {
  color: #527f9f;
  font-size: 11px;
  letter-spacing: 2px;
}

#utcClock {
  color: #06d3ff;
  font-size: 34px;
  font-weight: 700;
  letter-spacing: 4px;
}

#statusWrap {
  border: 1px solid #123f60;
  border-radius: 6px;
  background-color: rgba(7, 32, 51, 0.85);
}

#statusDot[online="false"] {
  background-color: #ff4b6a;
  border-radius: 6px;
}

#statusDot[online="true"] {
  background-color: #00de84;
  border-radius: 6px;
}

#statusText[online="false"] {
  color: #ff96ab;
}

#statusText[online="true"] {
  color: #9dffd0;
}

#statusText {
  font-size: 15px;
  font-weight: 700;
  letter-spacing: 2px;
}

#mainContent {
  background-color: #020c18;
}

#videoShell {
  border: 1px solid #083a58;
  border-radius: 7px;
  background-color: rgba(1, 10, 18, 0.96);
}

#liveBadge {
  border: 1px solid #123f61;
  border-radius: 5px;
  background-color: rgba(4, 20, 34, 0.85);
  color: #f5fcff;
  font-size: 15px;
  font-weight: 700;
  letter-spacing: 3px;
  min-height: 28px;
}

#liveBadge[online="true"] {
  border-color: #12d9ff;
}

#videoViewport {
  border: 1px solid #094267;
  border-radius: 7px;
  background-color: #000000;
}

#videoFeed {
  background-color: #000000;
}

#cornerLeft {
  border-top: 3px solid #00d4ff;
  border-left: 3px solid #00d4ff;
  border-top-left-radius: 1px;
  background: transparent;
}

#cornerRight {
  border-top: 3px solid #00d4ff;
  border-right: 3px solid #00d4ff;
  border-top-right-radius: 1px;
  background: transparent;
}

#streamMeta {
  color: #5c88a8;
  font-size: 11px;
  letter-spacing: 2px;
}

#rightPanel {
  background: transparent;
}

#controlCard {
  border: 1px solid #0b3b5d;
  border-radius: 8px;
  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 rgba(6, 30, 49, 0.9), stop:1 rgba(4, 22, 37, 0.9));
}

#controlTitle {
  color: #09d4ff;
  font-size: 11px;
  font-weight: 700;
  letter-spacing: 4px;
}

#fieldLabel {
  color: #5c88a8;
  font-size: 10px;
  letter-spacing: 3px;
}

#valueLabel {
  color: #07d0ff;
  font-size: 12px;
  font-weight: 700;
  min-width: 26px;
}

QPushButton {
  min-height: 34px;
  border-radius: 5px;
  border: 1px solid #1c4f73;
  background-color: rgba(7, 36, 59, 0.7);
  color: #d8efff;
  font-size: 11px;
  font-weight: 700;
  letter-spacing: 2px;
  padding: 0 8px;
}

QPushButton:hover {
  border-color: #10d8ff;
}

QPushButton:pressed {
  background-color: rgba(5, 53, 84, 0.85);
}

#btnPrimary {
  border-color: #1bbcf2;
  background-color: rgba(18, 99, 147, 0.55);
}

#btnDanger {
  border-color: #8f2f48;
  background-color: rgba(106, 25, 44, 0.65);
  color: #ffb7c3;
}

#btnGhost[active="true"] {
  border-color: #1ad2ff;
  background-color: rgba(10, 84, 130, 0.62);
  color: #eaffff;
}

#btnGhost[active="false"] {
  border-color: #1c4f73;
  background-color: rgba(7, 36, 59, 0.7);
  color: #d8efff;
}

QComboBox {
  min-height: 32px;
  border-radius: 5px;
  border: 1px solid #1a4d72;
  background-color: rgba(3, 20, 34, 0.95);
  color: #e2f8ff;
  padding: 0 8px;
  font-size: 11px;
  letter-spacing: 1px;
}

QComboBox::drop-down {
  border: 0;
  width: 20px;
}

QComboBox::down-arrow {
  image: none;
  border-left: 4px solid transparent;
  border-right: 4px solid transparent;
  border-top: 5px solid #9ec3de;
  margin-right: 6px;
}

QComboBox QAbstractItemView {
  border: 1px solid #1a4d72;
  background-color: #031a2e;
  selection-background-color: #0d4a70;
  color: #e2f8ff;
}

QSlider::groove:horizontal {
  height: 4px;
  border-radius: 2px;
  background: #133b58;
}

QSlider::sub-page:horizontal {
  background: #00d3ff;
  border-radius: 2px;
}

QSlider::handle:horizontal {
  width: 13px;
  margin: -5px 0;
  border-radius: 6px;
  border: 1px solid #1a4d72;
  background: #0de0ff;
}

#telemetryBar {
  border-top: 1px solid #0a3a5a;
  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #02101d, stop:1 #020d18);
}

#telemetryCard {
  background: transparent;
}

#telemetryCard[rightBorder="true"] {
  border-right: 1px solid #0a3a5a;
}

#telemetryTitle {
  color: #08d3ff;
  font-size: 11px;
  font-weight: 700;
  letter-spacing: 4px;
}

#telemetryRow {
  color: #527f9f;
  font-size: 11px;
  letter-spacing: 2px;
}
)");

  setStyleSheet(qss);
}

void MainWindow::setupConnections() {
  connect(recButton_, &QPushButton::clicked, this, &MainWindow::startFeed);
  connect(stopButton_, &QPushButton::clicked, this, &MainWindow::stopFeed);
  connect(captureButton_, &QPushButton::clicked, this, &MainWindow::captureSnapshot);

  auto* startShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+L")), this);
  connect(startShortcut, &QShortcut::activated, this, &MainWindow::startFeed);

  auto* stopShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+K")), this);
  connect(stopShortcut, &QShortcut::activated, this, &MainWindow::stopFeed);

  auto* snapshotShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+P")), this);
  connect(snapshotShortcut, &QShortcut::activated, this, &MainWindow::captureSnapshot);

  connect(zoomSlider_, &QSlider::valueChanged, this, [this](const int value) {
    zoomValueLabel_->setText(QString::number(value) + "%");
  });

  connect(focusSlider_, &QSlider::valueChanged, this, [this](const int value) {
    focusValueLabel_->setText(QString::number(value) + "%");
  });

  connect(zoomOnButton_, &QPushButton::clicked, this, [this] {
    digitalZoomEnabled_ = true;
    refreshToggleButton(zoomOnButton_, true);
    refreshToggleButton(zoomOffButton_, false);
  });

  connect(zoomOffButton_, &QPushButton::clicked, this, [this] {
    digitalZoomEnabled_ = false;
    refreshToggleButton(zoomOnButton_, false);
    refreshToggleButton(zoomOffButton_, true);
  });

  connect(focusAutoButton_, &QPushButton::clicked, this, [this] {
    refreshToggleButton(focusAutoButton_, true);
    refreshToggleButton(focusManualButton_, false);
    focusSlider_->setEnabled(false);
  });

  connect(focusManualButton_, &QPushButton::clicked, this, [this] {
    refreshToggleButton(focusAutoButton_, false);
    refreshToggleButton(focusManualButton_, true);
    focusSlider_->setEnabled(true);
  });
}

void MainWindow::initializeStream() {
  rtspUrl_ = qEnvironmentVariable("VIKRA_RTSP_URL", "rtsp://127.0.0.1:8554/cam");
  gstCommand_ = qEnvironmentVariable("VIKRA_GST_COMMAND").trimmed();

  player_ = new QMediaPlayer(this);
  player_->setVideoOutput(videoWidget_);

  gstProcess_ = new QProcess(this);
  frameTimeoutTimer_ = new QTimer(this);
  frameTimeoutTimer_->setSingleShot(true);
  frameTimeoutTimer_->setInterval(5000);
  reconnectTimer_ = new QTimer(this);
  reconnectTimer_->setSingleShot(true);
  reconnectTimer_->setInterval(1800);

  connect(frameTimeoutTimer_, &QTimer::timeout, this, [this] {
    if (!receivedFrameForCurrentCandidate_) {
      tryNextRtspCandidate("no frame from source");
    }
  });

  connect(reconnectTimer_, &QTimer::timeout, this, [this] {
    if (!reconnectEnabled_) {
      return;
    }

    rtspCandidateIndex_ = 0;
    openCurrentRtspCandidate();
  });

  connect(player_, &QMediaPlayer::playbackStateChanged, this,
      [this](const QMediaPlayer::PlaybackState state) {
        if (state == QMediaPlayer::PlayingState && receivedFrameForCurrentCandidate_) {
          setFeedState(true, "stream playing");
        }
      });

  connect(player_, &QMediaPlayer::errorOccurred, this,
      [this](QMediaPlayer::Error, const QString& errorString) {
        const QString reason = errorString.isEmpty() ? QStringLiteral("player error") : errorString;
        tryNextRtspCandidate(reason);
      });

  if (videoWidget_->videoSink()) {
    connect(videoWidget_->videoSink(), &QVideoSink::videoFrameChanged, this,
        [this](const QVideoFrame& frame) {
          if (!frame.isValid()) {
            return;
          }

          const QImage image = frame.toImage();
          if (!image.isNull()) {
            latestFrame_ = image;
            hasFrame_ = true;
            receivedFrameForCurrentCandidate_ = true;
            if (frameTimeoutTimer_) {
              frameTimeoutTimer_->stop();
            }
            if (reconnectTimer_) {
              reconnectTimer_->stop();
            }
            setFeedState(true, "stream online");
          }
        });
  }

  connect(gstProcess_, &QProcess::errorOccurred, this,
      [this](QProcess::ProcessError) {
        setFeedState(false, "gstreamer command failed");
      });
}

void MainWindow::buildRtspCandidates() {
  rtspCandidates_.clear();

  const QString base = rtspUrl_.trimmed();
  if (base.isEmpty()) {
    rtspCandidates_ << QStringLiteral("rtsp://127.0.0.1:8554/live");
  } else {
    rtspCandidates_ << base;
  }

  const QString tcpVariant = rtspTcpUrl(rtspCandidates_.constFirst());
  if (!rtspCandidates_.contains(tcpVariant)) {
    rtspCandidates_ << tcpVariant;
  }

  if (rtspCandidates_.constFirst().contains("/live", Qt::CaseInsensitive)) {
    const QString testVariant = rtspCandidates_.constFirst();
    const QString tcpTestVariant = tcpVariant;
    const QString liveToTest = testVariant;
    const QString tcpLiveToTest = tcpTestVariant;
    QString a = liveToTest;
    QString b = tcpLiveToTest;
    a.replace("/live", "/test", Qt::CaseInsensitive);
    b.replace("/live", "/test", Qt::CaseInsensitive);
    if (!rtspCandidates_.contains(a)) {
      rtspCandidates_ << a;
    }
    if (!rtspCandidates_.contains(b)) {
      rtspCandidates_ << b;
    }
  }

  const QString first = rtspCandidates_.constFirst();
  const QList<QPair<QString, QString>> replacements = {
      {"/live", "/cam"},
      {"/live", "/stream"},
      {"/test", "/cam"},
      {"/test", "/live"}
  };
  for (const auto& rep : replacements) {
    if (first.contains(rep.first, Qt::CaseInsensitive)) {
      QString variant = first;
      variant.replace(rep.first, rep.second, Qt::CaseInsensitive);
      if (!rtspCandidates_.contains(variant)) {
        rtspCandidates_ << variant;
      }
      const QString variantTcp = rtspTcpUrl(variant);
      if (!rtspCandidates_.contains(variantTcp)) {
        rtspCandidates_ << variantTcp;
      }
    }
  }
}

void MainWindow::openCurrentRtspCandidate() {
  if (!player_) {
    return;
  }

  if (rtspCandidates_.isEmpty() || rtspCandidateIndex_ < 0 || rtspCandidateIndex_ >= rtspCandidates_.size()) {
    setFeedState(false, "no valid rtsp candidates");
    return;
  }

  const QString currentUrl = rtspCandidates_.at(rtspCandidateIndex_);
  receivedFrameForCurrentCandidate_ = false;
  hasFrame_ = false;

  if (streamMetaLeftLabel_) {
    streamMetaLeftLabel_->setText(QString("H.264 · RTSP · %1").arg(currentUrl));
  }

  setFeedState(false, QString("connecting %1/%2").arg(rtspCandidateIndex_ + 1).arg(rtspCandidates_.size()));
  player_->stop();
  player_->setSource(QUrl::fromLocalFile("C:/Users/Faiza/test.mp4"));
  player_->play();

  if (frameTimeoutTimer_) {
    frameTimeoutTimer_->start();
  }
}

void MainWindow::tryNextRtspCandidate(const QString& reason) {
  if (frameTimeoutTimer_) {
    frameTimeoutTimer_->stop();
  }

  ++rtspCandidateIndex_;
  if (rtspCandidateIndex_ < rtspCandidates_.size()) {
    openCurrentRtspCandidate();
    return;
  }

  setFeedState(false, QString("rtsp failed: %1").arg(reason));
  scheduleReconnect();
}

void MainWindow::scheduleReconnect() {
  if (!reconnectEnabled_ || !reconnectTimer_) {
    return;
  }

  if (!reconnectTimer_->isActive()) {
    reconnectTimer_->start();
  }
}

void MainWindow::updateUtcClock() {
  utcClockLabel_->setText(QDateTime::currentDateTimeUtc().toString("HH:mm:ss 'UTC'"));
}

void MainWindow::updateStreamTimestamp() {
  streamMetaRightLabel_->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz"));
}

void MainWindow::setFeedState(const bool running, const QString& info) {
  feedActive_ = running;

  statusDot_->setProperty("online", running);
  statusTextLabel_->setProperty("online", running);
  liveBadgeLabel_->setProperty("online", running);

  statusTextLabel_->setText(running ? "ONLINE" : "OFFLINE");
  liveBadgeLabel_->setText(running ? "● LIVE" : "● IDLE");

  style()->unpolish(statusDot_);
  style()->polish(statusDot_);
  statusDot_->update();

  style()->unpolish(statusTextLabel_);
  style()->polish(statusTextLabel_);
  statusTextLabel_->update();

  style()->unpolish(liveBadgeLabel_);
  style()->polish(liveBadgeLabel_);
  liveBadgeLabel_->update();

  if (!info.trimmed().isEmpty() && streamMetaLeftLabel_) {
    streamMetaLeftLabel_->setText(QString("H.264 · %1").arg(info.left(72).toUpper()));
  }
}

void MainWindow::refreshToggleButton(QPushButton* button, const bool active) {
  if (!button) {
    return;
  }

  button->setProperty("active", active);
  style()->unpolish(button);
  style()->polish(button);
  button->update();
}

void MainWindow::startFeed() {
  reconnectEnabled_ = true;

  if (!gstCommand_.isEmpty() && gstProcess_ && gstProcess_->state() == QProcess::NotRunning) {
    gstProcess_->start("cmd", {"/C", gstCommand_});
  }

  if (!player_) {
    return;
  }

  buildRtspCandidates();
  rtspCandidateIndex_ = 0;
  if (reconnectTimer_) {
    reconnectTimer_->stop();
  }
  QTimer::singleShot(1000, this, [this] {
    if (reconnectEnabled_) {
      openCurrentRtspCandidate();
    }
  });
}

void MainWindow::stopFeed() {
  reconnectEnabled_ = false;

  if (frameTimeoutTimer_) {
    frameTimeoutTimer_->stop();
  }
  if (reconnectTimer_) {
    reconnectTimer_->stop();
  }

  if (player_) {
    player_->stop();
  }

  if (gstProcess_ && gstProcess_->state() != QProcess::NotRunning) {
    gstProcess_->terminate();
    if (!gstProcess_->waitForFinished(1200)) {
      gstProcess_->kill();
      gstProcess_->waitForFinished(800);
    }
  }

  setFeedState(false, "stopped");
}

void MainWindow::captureSnapshot() {
  int delayMs = 0;
  if (delayCombo_->currentIndex() == 1) {
    delayMs = 3000;
  } else if (delayCombo_->currentIndex() == 2) {
    delayMs = 5000;
  }

  if (delayMs > 0) {
    QTimer::singleShot(delayMs, this, &MainWindow::captureSnapshotNow);
  } else {
    captureSnapshotNow();
  }
}

void MainWindow::captureSnapshotNow() {
  if (!hasFrame_ || latestFrame_.isNull()) {
    return;
  }

  QString baseDir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
  if (baseDir.isEmpty()) {
    baseDir = QDir::currentPath();
  }

  QDir dir(baseDir + "/VikraCaptures");
  if (!dir.exists()) {
    dir.mkpath(".");
  }

  const QString fileName = QString("vikra_rtsp_capture_%1.jpg")
      .arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss"));
  const QString fullPath = dir.filePath(fileName);
  latestFrame_.save(fullPath, "JPG", 95);
}

QFrame* MainWindow::createControlCard(const QString& title, QWidget* content) {
  auto* card = new QFrame;
  card->setObjectName("controlCard");

  auto* layout = new QVBoxLayout(card);
  layout->setContentsMargins(10, 10, 10, 10);
  layout->setSpacing(8);

  auto* titleLabel = new QLabel(QString("◉ %1").arg(title));
  titleLabel->setObjectName("controlTitle");

  layout->addWidget(titleLabel);
  layout->addWidget(content);

  return card;
}
