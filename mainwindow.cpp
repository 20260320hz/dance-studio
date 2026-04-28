#include "mainwindow.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QFrame>
#include <QAudioDevice>
#include <QNativeGestureEvent>
#include <QScrollBar>
#include <QEvent>

// ─────────────────────────────────────────────────────────────
//  Global stylesheet — dark dance-room theme
// ─────────────────────────────────────────────────────────────
static const char *kAppStyle = R"(
QMainWindow, QWidget {
    background-color: #12121f;
    color: #e8e8f0;
    font-family: "PingFang SC", "Hiragino Sans GB", "Microsoft YaHei", sans-serif;
}

/* ── Header bar ────────────────────────────── */
QWidget#headerBar {
    background-color: #1c1c30;
    border-bottom: 1px solid #2a2a44;
}

/* ── Group boxes ───────────────────────────── */
QGroupBox {
    border: 1px solid #2a2a44;
    border-radius: 6px;
    margin-top: 8px;
    padding-top: 6px;
    font-size: 11px;
    color: #888;
}
QGroupBox::title {
    subcontrol-origin: margin;
    left: 8px;
    color: #9090b0;
}

/* ── Buttons ───────────────────────────────── */
QPushButton {
    background-color: #1e1e38;
    color: #d8d8f0;
    border: 1px solid #3a3a5a;
    border-radius: 5px;
    padding: 5px 10px;
    font-size: 12px;
}
QPushButton:hover {
    background-color: #2a2a4a;
    border-color: #6060a0;
}
QPushButton:pressed {
    background-color: #c0392b;
    border-color: #e74c3c;
}
QPushButton:checked {
    background-color: #8e44ad;
    border-color: #9b59b6;
    color: #ffffff;
}
QPushButton:disabled {
    background-color: #181828;
    color: #505060;
    border-color: #252535;
}

/* ── Sliders ───────────────────────────────── */
QSlider::groove:horizontal {
    height: 5px;
    background: #252540;
    border-radius: 2px;
}
QSlider::handle:horizontal {
    background: #e74c3c;
    width: 14px;
    height: 14px;
    margin: -5px 0;
    border-radius: 7px;
}
QSlider::sub-page:horizontal {
    background: #8e44ad;
    border-radius: 2px;
}

/* ── Line edits & spin boxes ───────────────── */
QLineEdit, QSpinBox {
    background-color: #1e1e38;
    border: 1px solid #3a3a5a;
    border-radius: 4px;
    padding: 3px 6px;
    color: #e8e8f0;
    font-size: 12px;
}
QLineEdit:focus, QSpinBox:focus {
    border-color: #8e44ad;
}
QSpinBox::up-button, QSpinBox::down-button {
    background-color: #2a2a4a;
    border: none;
    width: 16px;
}

/* ── Combo box (audio device selector) ─────── */
QComboBox {
    background-color: #1e1e38;
    border: 1px solid #3a3a5a;
    border-radius: 5px;
    padding: 4px 8px;
    color: #e8e8f0;
    min-width: 190px;
    font-size: 12px;
}
QComboBox:hover       { border-color: #6060a0; }
QComboBox::drop-down  { border: none; width: 20px; }
QComboBox QAbstractItemView {
    background-color: #1e1e38;
    border: 1px solid #3a3a5a;
    color: #e8e8f0;
    selection-background-color: #8e44ad;
}

/* ── Mode navigation buttons ────────────────── */
QPushButton#modeNavBtn {
    min-width: 88px;
    min-height: 30px;
    padding: 4px 12px;
    font-size: 12px;
    border-radius: 15px;
}
QPushButton#modeNavBtn:checked {
    background-color: #8e44ad;
    border-color: #9b59b6;
    color: #ffffff;
}

/* ── Separator line ────────────────────────── */
QFrame[frameShape="4"], QFrame[frameShape="5"] {
    color: #2a2a44;
}

/* ── Scroll bars ───────────────────────────── */
QScrollBar:vertical {
    background: #1a1a2e;
    width: 8px;
}
QScrollBar::handle:vertical {
    background: #3a3a5a;
    border-radius: 4px;
}
)";

// ─────────────────────────────────────────────────────────────
//  MainWindow
// ─────────────────────────────────────────────────────────────
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("DS-CLR 舞蹈房助手");
    setMinimumSize(1100, 680);
    resize(1400, 820);

    applyGlobalStyle();
    setupUI();

    // Monitor system audio device changes (Bluetooth connect / disconnect)
    m_mediaDevices = new QMediaDevices(this);
    connect(m_mediaDevices, &QMediaDevices::audioOutputsChanged,
            this, &MainWindow::refreshAudioDevices);

    refreshAudioDevices(); // Populate combo on startup
}

void MainWindow::applyGlobalStyle()
{
    setStyleSheet(kAppStyle);
}

void MainWindow::setupUI()
{
    QWidget *central = new QWidget(this);
    setCentralWidget(central);

    QVBoxLayout *root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ── Header bar ──────────────────────────────────────────
    QWidget *header = new QWidget;
    header->setObjectName("headerBar");
    header->setFixedHeight(48);

    QHBoxLayout *hdrLayout = new QHBoxLayout(header);
    hdrLayout->setContentsMargins(16, 6, 16, 6);
    hdrLayout->setSpacing(12);

    QLabel *logo = new QLabel("DS-CLR  舞蹈房助手");
    logo->setStyleSheet(
        "font-size: 17px; font-weight: bold; "
        "color: #e74c3c; letter-spacing: 1px;"
    );

    QLabel *audioIcon = new QLabel("🎧 音频输出：");
    audioIcon->setStyleSheet("font-size: 12px; color: #9090b0;");

    m_trainingModeBtn = new QPushButton("训练模式");
    m_trainingModeBtn->setObjectName("modeNavBtn");
    m_trainingModeBtn->setCheckable(true);
    m_followModeBtn = new QPushButton("跟练模式");
    m_followModeBtn->setObjectName("modeNavBtn");
    m_followModeBtn->setCheckable(true);

    m_audioDeviceCombo = new QComboBox;
    m_audioDeviceCombo->setToolTip(
        "选择音频输出设备。连接蓝牙耳机后，从此列表选择对应设备即可通过蓝牙收听视频声音。"
    );

    QLabel *hint = new QLabel("提示：蓝牙耳机连接后在此选择");
    hint->setStyleSheet("font-size: 11px; color: #606080;");

    hdrLayout->addWidget(logo);
    hdrLayout->addSpacing(10);
    hdrLayout->addWidget(m_trainingModeBtn);
    hdrLayout->addWidget(m_followModeBtn);
    hdrLayout->addStretch();
    hdrLayout->addWidget(hint);
    hdrLayout->addWidget(audioIcon);
    hdrLayout->addWidget(m_audioDeviceCombo);

    root->addWidget(header);
    m_scrollArea = new QScrollArea;
    m_scrollArea->setWidgetResizable(false);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    root->addWidget(m_scrollArea, 1);

    m_contentWidget = new QWidget;
    m_scrollArea->setWidget(m_contentWidget);
    QVBoxLayout *contentLayout = new QVBoxLayout(m_contentWidget);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);

    // ── Thin separator ───────────────────────────────────────
    QFrame *sep = new QFrame;
    sep->setFrameShape(QFrame::HLine);
    sep->setFixedHeight(1);
    contentLayout->addWidget(sep);

    // ── Mode pages ───────────────────────────────────────────
    m_modeStack = new QStackedWidget;

    QWidget *trainingPage = new QWidget;
    QHBoxLayout *trainingLayout = new QHBoxLayout(trainingPage);
    trainingLayout->setContentsMargins(10, 10, 10, 10);
    trainingLayout->setSpacing(10);
    m_trainingPlayer = new VideoPlayerWidget("训练模式", true, this);
    trainingLayout->addWidget(m_trainingPlayer);

    QWidget *followPage = new QWidget;
    QHBoxLayout *followLayout = new QHBoxLayout(followPage);
    followLayout->setContentsMargins(10, 10, 10, 10);
    followLayout->setSpacing(10);
    m_followLeftPlayer  = new VideoPlayerWidget("跟练视频 A", true, this);
    m_followRightPlayer = new VideoPlayerWidget("跟练视频 B", true, this);
    followLayout->addWidget(m_followLeftPlayer);

    QFrame *divider = new QFrame;
    divider->setFrameShape(QFrame::VLine);
    divider->setFixedWidth(1);
    followLayout->addWidget(divider);
    followLayout->addWidget(m_followRightPlayer);

    m_modeStack->addWidget(trainingPage);
    m_modeStack->addWidget(followPage);
    contentLayout->addWidget(m_modeStack, 1);

    m_allPlayers = {m_trainingPlayer, m_followLeftPlayer, m_followRightPlayer};

    // ── Audio device selection signal ────────────────────────
    connect(m_audioDeviceCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onAudioDeviceChanged);
    connect(m_trainingModeBtn, &QPushButton::clicked, this, &MainWindow::onSwitchToTrainingMode);
    connect(m_followModeBtn, &QPushButton::clicked, this, &MainWindow::onSwitchToFollowMode);

    onSwitchToTrainingMode();
    m_baseContentSize = QSize(1400, 772);
    m_contentWidget->resize(m_baseContentSize);
}

void MainWindow::refreshAudioDevices()
{
    m_audioDeviceCombo->blockSignals(true);
    m_audioDeviceCombo->clear();

    const QList<QAudioDevice> devices = QMediaDevices::audioOutputs();
    for (const QAudioDevice &dev : devices) {
        m_audioDeviceCombo->addItem(dev.description(),
                                    QVariant::fromValue(dev));
    }

    // Pre-select the system default output device
    const QAudioDevice defaultDev = QMediaDevices::defaultAudioOutput();
    for (int i = 0; i < m_audioDeviceCombo->count(); ++i) {
        if (m_audioDeviceCombo->itemData(i).value<QAudioDevice>().id()
                == defaultDev.id()) {
            m_audioDeviceCombo->setCurrentIndex(i);
            break;
        }
    }

    m_audioDeviceCombo->blockSignals(false);
    onAudioDeviceChanged(m_audioDeviceCombo->currentIndex());
}

void MainWindow::onAudioDeviceChanged(int index)
{
    if (index < 0) return;
    const QAudioDevice dev =
        m_audioDeviceCombo->itemData(index).value<QAudioDevice>();
    for (VideoPlayerWidget *player : m_allPlayers) {
        if (player) {
            player->setAudioDevice(dev);
        }
    }
}

bool MainWindow::event(QEvent *event)
{
    if (event->type() == QEvent::NativeGesture) {
        auto *gesture = static_cast<QNativeGestureEvent *>(event);
        if (gesture->gestureType() == Qt::ZoomNativeGesture) {
            const double delta = gesture->value();
            const double nextScale = qBound(1.0, m_zoomFactor * (1.0 + delta), 2.5);
            const QPoint globalPos = gesture->globalPosition().toPoint();
            const QPoint viewportPos = m_scrollArea->viewport()->mapFromGlobal(globalPos);
            applyZoom(nextScale, viewportPos);
            return true;
        }
    }
    return QMainWindow::event(event);
}

void MainWindow::onSwitchToTrainingMode()
{
    m_modeStack->setCurrentIndex(0);
    setModeButtonState(true);
}

void MainWindow::onSwitchToFollowMode()
{
    m_modeStack->setCurrentIndex(1);
    setModeButtonState(false);
}

void MainWindow::setModeButtonState(bool trainingActive)
{
    m_trainingModeBtn->blockSignals(true);
    m_followModeBtn->blockSignals(true);
    m_trainingModeBtn->setChecked(trainingActive);
    m_followModeBtn->setChecked(!trainingActive);
    m_trainingModeBtn->blockSignals(false);
    m_followModeBtn->blockSignals(false);
}

void MainWindow::applyZoom(double zoomFactor, const QPoint &viewportPos)
{
    if (!m_scrollArea || !m_contentWidget) return;
    if (zoomFactor < 1.0 || zoomFactor > 2.5) return;

    const double oldZoom = m_zoomFactor;
    if (qFuzzyCompare(oldZoom, zoomFactor)) return;
    m_zoomFactor = zoomFactor;

    const double contentX = m_scrollArea->horizontalScrollBar()->value() + viewportPos.x();
    const double contentY = m_scrollArea->verticalScrollBar()->value() + viewportPos.y();
    const double logicalX = contentX / oldZoom;
    const double logicalY = contentY / oldZoom;

    const QSize scaledSize(qRound(m_baseContentSize.width() * m_zoomFactor),
                           qRound(m_baseContentSize.height() * m_zoomFactor));
    m_contentWidget->resize(scaledSize);

    m_scrollArea->horizontalScrollBar()->setValue(
        qRound(logicalX * m_zoomFactor - viewportPos.x()));
    m_scrollArea->verticalScrollBar()->setValue(
        qRound(logicalY * m_zoomFactor - viewportPos.y()));
}
