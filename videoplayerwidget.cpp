#include "videoplayerwidget.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QStandardPaths>
#include <QDateTime>
#include <QUrl>
#include <QDir>
#include <QSizePolicy>
#include <QResizeEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QMediaDevices>

// ═════════════════════════════════════════════════════════════
//  VideoView
// ═════════════════════════════════════════════════════════════

VideoView::VideoView(QWidget *parent)
    : QGraphicsView(parent)
{
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setBackgroundBrush(QBrush(QColor(0, 0, 0)));
    setRenderHint(QPainter::SmoothPixmapTransform);
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    setOptimizationFlag(QGraphicsView::DontAdjustForAntialiasing, true);
    setDragMode(QGraphicsView::NoDrag);
}

void VideoView::setVideoItem(QGraphicsVideoItem *item)
{
    m_videoItem = item;
}

void VideoView::refitView()
{
    if (m_videoItem && !m_videoItem->size().isEmpty())
        fitInView(m_videoItem, Qt::KeepAspectRatio);
}

void VideoView::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
    refitView();
}

void VideoView::mousePressEvent(QMouseEvent *event)
{
    emit clicked();
    QGraphicsView::mousePressEvent(event);
}

// ═════════════════════════════════════════════════════════════
//  VideoPlayerWidget
// ═════════════════════════════════════════════════════════════

VideoPlayerWidget::VideoPlayerWidget(const QString &title,
                                     bool withRecorder,
                                     QWidget *parent)
    : QWidget(parent)
{
    // ── 播放器 ────────────────────────────────────────────────
    m_player      = new QMediaPlayer(this);
    m_audioOutput = new QAudioOutput(this);
    m_audioOutput->setDevice(QMediaDevices::defaultAudioOutput());
    m_audioOutput->setVolume(1.0f);
    m_player->setAudioOutput(m_audioOutput);

    // ── 视频渲染组件（播放器用） ──────────────────────────────
    m_scene     = new QGraphicsScene(this);
    m_videoItem = new QGraphicsVideoItem;
    m_scene->addItem(m_videoItem);
    m_player->setVideoOutput(m_videoItem);

    m_view = new VideoView(this);
    m_view->setScene(m_scene);
    m_view->setVideoItem(m_videoItem);

    // ── AB 循环定时器 ─────────────────────────────────────────
    m_abTimer = new QTimer(this);
    m_abTimer->setInterval(50);
    connect(m_abTimer, &QTimer::timeout, this, &VideoPlayerWidget::checkABLoop);

    // ── 构建界面 ───────────────────────────────────────────────
    buildUI(title, withRecorder);

    // ── 播放器信号 ────────────────────────────────────────────
    connect(m_player, &QMediaPlayer::positionChanged,
            this, &VideoPlayerWidget::onPositionChanged);
    connect(m_player, &QMediaPlayer::durationChanged,
            this, &VideoPlayerWidget::onDurationChanged);
    connect(m_player, &QMediaPlayer::playbackStateChanged,
            this, &VideoPlayerWidget::onPlaybackStateChanged);
    connect(m_videoItem, &QGraphicsVideoItem::nativeSizeChanged,
            this, &VideoPlayerWidget::onVideoNativeSizeChanged);

    // 点击视频区域 → 播放/暂停
    connect(m_view, &VideoView::clicked, this, &VideoPlayerWidget::onPlayPause);
}

VideoPlayerWidget::~VideoPlayerWidget()
{
    m_abTimer->stop();
    if (m_recording && m_recorder) {
        m_recorder->stop();
    }
    if (m_camera) {
        m_camera->stop();
    }
}

// ─────────────────────────────────────────────────────────────
//  音频设备切换（蓝牙适配）
// ─────────────────────────────────────────────────────────────
void VideoPlayerWidget::setAudioDevice(const QAudioDevice &device)
{
    if (m_audioOutput)
        m_audioOutput->setDevice(device);
}

// ─────────────────────────────────────────────────────────────
//  界面构建
// ─────────────────────────────────────────────────────────────
void VideoPlayerWidget::buildUI(const QString &title, bool withRecorder)
{
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(4, 4, 4, 4);
    root->setSpacing(5);

    // ── 标题 ──────────────────────────────────────────────────
    QLabel *titleLabel = new QLabel(title);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet(
        "font-size: 14px; font-weight: bold; color: #e74c3c;"
        "background: #1c1c30; border-radius: 4px; padding: 4px 0;"
    );
    root->addWidget(titleLabel);

    // ── 显示区域：QStackedWidget（播放器 / 摄像头预览） ────────
    if (withRecorder) {
        // 右侧才需要摄像头预览，用 StackedWidget 切换
        m_displayStack = new QStackedWidget(this);
        m_displayStack->setMinimumSize(380, 260);
        m_displayStack->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

        // index 0：播放器视图
        m_view->setParent(m_displayStack);
        m_displayStack->addWidget(m_view);          // index 0

        // index 1：摄像头预览
        m_cameraWidget = new QVideoWidget(m_displayStack);
        m_cameraWidget->setStyleSheet("background: black;");
        m_displayStack->addWidget(m_cameraWidget);  // index 1

        m_displayStack->setCurrentIndex(0); // 默认显示播放器
        root->addWidget(m_displayStack, 1);
    } else {
        // 左侧只有播放器
        m_view->setMinimumSize(380, 260);
        m_view->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        root->addWidget(m_view, 1);
    }

    // ── 进度条 + 时间标签 ─────────────────────────────────────
    {
        QHBoxLayout *row = new QHBoxLayout;
        row->setContentsMargins(0, 0, 0, 0);
        row->setSpacing(6);

        m_progressSlider = new QSlider(Qt::Horizontal);
        m_progressSlider->setRange(0, 10000);
        m_progressSlider->setValue(0);
        m_progressSlider->setToolTip("拖动进度条跳转位置");

        m_timeLabel = new QLabel("00:00 / 00:00");
        m_timeLabel->setFixedWidth(115);
        m_timeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_timeLabel->setStyleSheet("font-size: 11px; color: #8888aa;");

        row->addWidget(m_progressSlider);
        row->addWidget(m_timeLabel);
        root->addLayout(row);

        connect(m_progressSlider, &QSlider::sliderPressed,
                this, &VideoPlayerWidget::onProgressSliderPressed);
        connect(m_progressSlider, &QSlider::sliderReleased,
                this, &VideoPlayerWidget::onProgressSliderReleased);
        connect(m_progressSlider, &QSlider::sliderMoved,
                this, &VideoPlayerWidget::onProgressSliderMoved);
    }

    // ── 第一行控制：播放/暂停 · 导入 · 镜像 ─────────────────
    {
        QHBoxLayout *row = new QHBoxLayout;
        row->setContentsMargins(0, 0, 0, 0);
        row->setSpacing(6);

        m_playPauseBtn = new QPushButton("▶  播放");
        m_playPauseBtn->setFixedHeight(30);
        m_playPauseBtn->setToolTip("播放 / 暂停（也可直接点击视频区域）");

        m_importBtn = new QPushButton("📂  导入视频");
        m_importBtn->setFixedHeight(30);
        m_importBtn->setToolTip("导入 MP4 / MOV / AVI / MKV 视频文件");

        m_mirrorBtn = new QPushButton("↔  镜像");
        m_mirrorBtn->setFixedHeight(30);
        m_mirrorBtn->setCheckable(true);
        m_mirrorBtn->setToolTip("水平镜像翻转画面");

        row->addWidget(m_playPauseBtn);
        row->addWidget(m_importBtn);
        row->addWidget(m_mirrorBtn);
        root->addLayout(row);

        connect(m_playPauseBtn, &QPushButton::clicked, this, &VideoPlayerWidget::onPlayPause);
        connect(m_importBtn,    &QPushButton::clicked, this, &VideoPlayerWidget::onImport);
        connect(m_mirrorBtn,    &QPushButton::toggled, this, [this](bool) { onMirrorToggled(); });
    }

    // ── 第二行控制：倍速 ──────────────────────────────────────
    {
        QHBoxLayout *row = new QHBoxLayout;
        row->setContentsMargins(0, 0, 0, 0);
        row->setSpacing(6);

        QLabel *lbl = new QLabel("倍速");
        lbl->setStyleSheet("font-size: 12px; color: #9090b0;");
        lbl->setFixedWidth(30);

        m_speedSlider = new QSlider(Qt::Horizontal);
        m_speedSlider->setRange(1, 200);
        m_speedSlider->setValue(100);
        m_speedSlider->setToolTip("0.01x ~ 2.00x");

        m_speedEdit = new QLineEdit("1.00");
        m_speedEdit->setFixedWidth(52);
        m_speedEdit->setAlignment(Qt::AlignCenter);
        m_speedEdit->setToolTip("手动输入倍速后按回车（如 1.67）");

        QLabel *xLbl = new QLabel("x");
        xLbl->setStyleSheet("font-size: 13px; color: #e74c3c; font-weight: bold;");
        xLbl->setFixedWidth(12);

        row->addWidget(lbl);
        row->addWidget(m_speedSlider);
        row->addWidget(m_speedEdit);
        row->addWidget(xLbl);
        root->addLayout(row);

        connect(m_speedSlider, &QSlider::valueChanged,
                this, &VideoPlayerWidget::onSpeedSliderChanged);
        connect(m_speedEdit, &QLineEdit::returnPressed,
                this, &VideoPlayerWidget::onSpeedEditFinished);
        connect(m_speedEdit, &QLineEdit::editingFinished,
                this, &VideoPlayerWidget::onSpeedEditFinished);
    }

    // ── AB 循环 ───────────────────────────────────────────────
    {
        QGroupBox *abBox = new QGroupBox("AB 循环");
        QHBoxLayout *abRow = new QHBoxLayout(abBox);
        abRow->setContentsMargins(6, 2, 6, 4);
        abRow->setSpacing(5);

        m_setABtn = new QPushButton("设 A 点");
        m_setABtn->setFixedHeight(26);
        m_setABtn->setToolTip("将当前位置设为循环起点 A");

        m_setBBtn = new QPushButton("设 B 点");
        m_setBBtn->setFixedHeight(26);
        m_setBBtn->setToolTip("将当前位置设为循环终点 B");

        m_abInfoLabel = new QLabel("A: --  |  B: --");
        m_abInfoLabel->setStyleSheet("font-size: 11px; color: #8888aa;");
        m_abInfoLabel->setMinimumWidth(130);

        QLabel *cntLbl = new QLabel("次数");
        cntLbl->setStyleSheet("font-size: 11px; color: #9090b0;");

        m_loopCountSpin = new QSpinBox;
        m_loopCountSpin->setRange(0, 999);
        m_loopCountSpin->setValue(0);
        m_loopCountSpin->setSpecialValueText("∞");
        m_loopCountSpin->setFixedWidth(58);
        m_loopCountSpin->setToolTip("循环次数（0 = 无限）");

        m_abToggleBtn = new QPushButton("开启循环");
        m_abToggleBtn->setFixedHeight(26);
        m_abToggleBtn->setCheckable(true);

        abRow->addWidget(m_setABtn);
        abRow->addWidget(m_setBBtn);
        abRow->addWidget(m_abInfoLabel, 1);
        abRow->addWidget(cntLbl);
        abRow->addWidget(m_loopCountSpin);
        abRow->addWidget(m_abToggleBtn);
        root->addWidget(abBox);

        connect(m_setABtn,     &QPushButton::clicked, this, &VideoPlayerWidget::onSetA);
        connect(m_setBBtn,     &QPushButton::clicked, this, &VideoPlayerWidget::onSetB);
        connect(m_abToggleBtn, &QPushButton::clicked, this, &VideoPlayerWidget::onToggleABLoop);
    }

    // ── 摄像头录制（仅右侧） ──────────────────────────────────
    if (withRecorder) {
        QHBoxLayout *recRow = new QHBoxLayout;
        recRow->setContentsMargins(0, 2, 0, 0);

        m_recordBtn = new QPushButton("⏺  开始录制");
        m_recordBtn->setFixedHeight(34);
        m_recordBtn->setToolTip("录制摄像头画面，停止后自动保存到 ~/Movies/");
        m_recordBtn->setStyleSheet(
            "QPushButton { background-color:#2a1010; border:1px solid #7a0000;"
            "  border-radius:5px; color:#ff7070; font-size:13px; font-weight:bold; }"
            "QPushButton:hover  { background-color:#7a0000; }"
            "QPushButton:pressed{ background-color:#cc0000; }"
        );
        recRow->addWidget(m_recordBtn);
        root->addLayout(recRow);

        connect(m_recordBtn, &QPushButton::clicked, this, &VideoPlayerWidget::onRecord);

        // ── 初始化摄像头 & 录制器 ──────────────────────────────
        m_camera   = new QCamera(this);
        m_capture  = new QMediaCaptureSession(this);
        m_recorder = new QMediaRecorder(this);

        m_capture->setCamera(m_camera);
        m_capture->setRecorder(m_recorder);
        // 将摄像头画面输出到 QVideoWidget（稳定，不与播放器 item 竞争）
        m_capture->setVideoOutput(m_cameraWidget);

        // 摄像头激活后再调用 record()，避免时序问题
        connect(m_camera, &QCamera::activeChanged, this, [this](bool active) {
            if (active && m_recording &&
                m_recorder->recorderState() == QMediaRecorder::StoppedState) {
                m_recorder->record();
            }
        });

        // 录制出错
        connect(m_recorder, &QMediaRecorder::errorOccurred, this,
                [this](QMediaRecorder::Error, const QString &msg) {
            QMessageBox::warning(this, "录制错误", "录制出现错误：\n" + msg);
            m_recording = false;
            if (m_camera) m_camera->stop();
            showPlayerView();
            m_recordBtn->setText("⏺  开始录制");
            m_recordBtn->setStyleSheet(
                "QPushButton { background-color:#2a1010; border:1px solid #7a0000;"
                "  border-radius:5px; color:#ff7070; font-size:13px; font-weight:bold; }"
                "QPushButton:hover  { background-color:#7a0000; }"
                "QPushButton:pressed{ background-color:#cc0000; }"
            );
        });
    }
}

// ─────────────────────────────────────────────────────────────
//  显示切换辅助
// ─────────────────────────────────────────────────────────────
void VideoPlayerWidget::showCameraPreview()
{
    if (m_displayStack)
        m_displayStack->setCurrentIndex(1); // QVideoWidget
}

void VideoPlayerWidget::showPlayerView()
{
    if (m_displayStack)
        m_displayStack->setCurrentIndex(0); // QGraphicsView
}

// ─────────────────────────────────────────────────────────────
//  播放 / 暂停
// ─────────────────────────────────────────────────────────────
void VideoPlayerWidget::onPlayPause()
{
    if (m_recording) return; // 录制中不响应播放/暂停
    if (m_player->source().isEmpty()) return;

    if (m_player->playbackState() == QMediaPlayer::PlayingState)
        m_player->pause();
    else
        m_player->play();
}

void VideoPlayerWidget::onPlaybackStateChanged(QMediaPlayer::PlaybackState state)
{
    switch (state) {
    case QMediaPlayer::PlayingState:
        m_playPauseBtn->setText("⏸  暂停");  break;
    case QMediaPlayer::PausedState:
    case QMediaPlayer::StoppedState:
        m_playPauseBtn->setText("▶  播放");  break;
    }
}

// ─────────────────────────────────────────────────────────────
//  进度条
// ─────────────────────────────────────────────────────────────
void VideoPlayerWidget::onProgressSliderPressed()  { m_sliderDragging = true; }

void VideoPlayerWidget::onProgressSliderReleased()
{
    m_sliderDragging = false;
    if (m_player->duration() > 0)
        m_player->setPosition((qint64)m_progressSlider->value()
                              * m_player->duration() / 10000);
}

void VideoPlayerWidget::onProgressSliderMoved(int value)
{
    if (m_player->duration() > 0) {
        const qint64 pos = (qint64)value * m_player->duration() / 10000;
        m_timeLabel->setText(msToStr(pos) + " / " + msToStr(m_player->duration()));
    }
}

void VideoPlayerWidget::onPositionChanged(qint64 pos)
{
    if (!m_sliderDragging && m_player->duration() > 0) {
        m_progressSlider->setValue((int)((double)pos / m_player->duration() * 10000.0));
        m_timeLabel->setText(msToStr(pos) + " / " + msToStr(m_player->duration()));
    }
}

void VideoPlayerWidget::onDurationChanged(qint64 dur)
{
    m_timeLabel->setText(msToStr(0) + " / " + msToStr(dur));
}

// ─────────────────────────────────────────────────────────────
//  倍速控制
// ─────────────────────────────────────────────────────────────
void VideoPlayerWidget::onSpeedSliderChanged(int val)
{
    const double speed = val / 100.0;
    m_player->setPlaybackRate(speed);
    m_speedEdit->blockSignals(true);
    m_speedEdit->setText(QString::number(speed, 'f', 2));
    m_speedEdit->blockSignals(false);
}

void VideoPlayerWidget::onSpeedEditFinished()
{
    bool ok = false;
    double speed = m_speedEdit->text().trimmed().toDouble(&ok);
    if (!ok) {
        m_speedEdit->blockSignals(true);
        m_speedEdit->setText(QString::number(m_speedSlider->value() / 100.0, 'f', 2));
        m_speedEdit->blockSignals(false);
        return;
    }
    speed = qBound(0.01, speed, 2.0);
    m_player->setPlaybackRate(speed);
    m_speedSlider->blockSignals(true);
    m_speedSlider->setValue(qRound(speed * 100));
    m_speedSlider->blockSignals(false);
    m_speedEdit->blockSignals(true);
    m_speedEdit->setText(QString::number(speed, 'f', 2));
    m_speedEdit->blockSignals(false);
}

// ─────────────────────────────────────────────────────────────
//  镜像翻转
// ─────────────────────────────────────────────────────────────
void VideoPlayerWidget::onMirrorToggled()
{
    m_mirrored = m_mirrorBtn->isChecked();
    applyMirrorTransform();
}

void VideoPlayerWidget::applyMirrorTransform()
{
    const qreal w = m_videoItem->boundingRect().width();
    if (w <= 0.0) return;
    if (m_mirrored)
        m_videoItem->setTransform(QTransform(-1, 0, 0, 1, w, 0));
    else
        m_videoItem->setTransform(QTransform());
    m_view->refitView();
}

// ─────────────────────────────────────────────────────────────
//  视频导入
// ─────────────────────────────────────────────────────────────
void VideoPlayerWidget::onImport()
{
    const QString path = QFileDialog::getOpenFileName(
        this, "选择视频文件",
        QStandardPaths::writableLocation(QStandardPaths::MoviesLocation),
        "视频文件 (*.mp4 *.mov *.avi *.mkv *.m4v *.wmv);;所有文件 (*)"
    );
    if (path.isEmpty()) return;

    // 如果正在录制，先停止
    if (m_recording) {
        if (m_recorder) m_recorder->stop();
        if (m_camera)   m_camera->stop();
        m_recording = false;
        showPlayerView();
    }

    m_player->stop();
    m_player->setSource(QUrl::fromLocalFile(path));
    m_player->play();

    m_aPoint = -1;  m_bPoint = -1;
    m_abEnabled = false;
    m_abTimer->stop();
    m_abToggleBtn->setChecked(false);
    m_abToggleBtn->setText("开启循环");
    updateABLabel();
}

// ─────────────────────────────────────────────────────────────
//  AB 循环
// ─────────────────────────────────────────────────────────────
void VideoPlayerWidget::onSetA()
{
    m_aPoint = m_player->position();
    updateABLabel();
}

void VideoPlayerWidget::onSetB()
{
    m_bPoint = m_player->position();
    updateABLabel();
}

void VideoPlayerWidget::onToggleABLoop()
{
    if (!m_abToggleBtn->isChecked()) {
        m_abEnabled = false;
        m_abTimer->stop();
        m_abToggleBtn->setText("开启循环");
        return;
    }
    if (m_aPoint < 0 || m_bPoint < 0) {
        QMessageBox::information(this, "AB 循环", "请先设置 A 点和 B 点。");
        m_abToggleBtn->setChecked(false);
        return;
    }
    if (m_aPoint >= m_bPoint) {
        QMessageBox::information(this, "AB 循环", "A 点必须早于 B 点。");
        m_abToggleBtn->setChecked(false);
        return;
    }
    const int count = m_loopCountSpin->value();
    m_loopsLeft = (count == 0) ? -1 : count;
    m_abEnabled = true;
    m_abToggleBtn->setText("关闭循环");
    m_player->setPosition(m_aPoint);
    if (m_player->playbackState() != QMediaPlayer::PlayingState)
        m_player->play();
    m_abTimer->start();
}

void VideoPlayerWidget::checkABLoop()
{
    if (!m_abEnabled || m_aPoint < 0 || m_bPoint < 0) return;
    if (m_player->position() >= m_bPoint) {
        if (m_loopsLeft == -1) {
            m_player->setPosition(m_aPoint);
        } else if (m_loopsLeft > 1) {
            --m_loopsLeft;
            m_player->setPosition(m_aPoint);
        } else {
            m_abEnabled = false;
            m_abTimer->stop();
            m_abToggleBtn->setChecked(false);
            m_abToggleBtn->setText("开启循环");
        }
    }
}

void VideoPlayerWidget::updateABLabel()
{
    const QString a = (m_aPoint >= 0) ? msToStr(m_aPoint) : "--";
    const QString b = (m_bPoint >= 0) ? msToStr(m_bPoint) : "--";
    m_abInfoLabel->setText("A: " + a + "  |  B: " + b);
}

// ─────────────────────────────────────────────────────────────
//  摄像头录制
// ─────────────────────────────────────────────────────────────
void VideoPlayerWidget::startRecordingInternal()
{
    // 确保输出目录存在
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    QDir().mkpath(dir);
    m_lastSavePath = dir + "/DS-CLR_"
        + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss") + ".mp4";

    // 配置录制格式
    QMediaFormat fmt;
    fmt.setFileFormat(QMediaFormat::MPEG4);
    fmt.setVideoCodec(QMediaFormat::VideoCodec::H264);
    fmt.setAudioCodec(QMediaFormat::AudioCodec::AAC);
    m_recorder->setMediaFormat(fmt);
    m_recorder->setQuality(QMediaRecorder::NormalQuality);
    m_recorder->setOutputLocation(QUrl::fromLocalFile(m_lastSavePath));

    // 暂停播放器，切换到摄像头预览画面
    m_player->pause();
    showCameraPreview();

    // 标记录制状态，启动摄像头
    // 实际的 record() 调用在 QCamera::activeChanged 信号里触发（避免时序问题）
    m_recording = true;
    m_camera->start();

    m_recordBtn->setText("⏹  停止录制");
    m_recordBtn->setStyleSheet(
        "QPushButton { background-color:#cc0000; border:1px solid #ff4444;"
        "  border-radius:5px; color:#ffffff; font-size:13px; font-weight:bold; }"
        "QPushButton:hover  { background-color:#ff2222; }"
        "QPushButton:pressed{ background-color:#ff0000; }"
    );
}

void VideoPlayerWidget::onRecord()
{
    if (!m_recorder) return;

    if (!m_recording) {
        // ── 权限检查 ──────────────────────────────────────────
        QCameraPermission camPerm;
        switch (qApp->checkPermission(camPerm)) {
        case Qt::PermissionStatus::Undetermined:
            qApp->requestPermission(camPerm, this, [this](const QPermission &p) {
                if (p.status() == Qt::PermissionStatus::Granted)
                    onRecord(); // 授权后重新调用
                else
                    QMessageBox::warning(this, "权限不足",
                        "摄像头权限被拒绝。\n"
                        "请前往：系统设置 → 隐私与安全性 → 摄像头\n"
                        "手动开启 DS-CLR 权限后重试。");
            });
            return;
        case Qt::PermissionStatus::Denied:
            QMessageBox::warning(this, "权限不足",
                "摄像头权限被拒绝。\n"
                "请前往：系统设置 → 隐私与安全性 → 摄像头\n"
                "手动开启 DS-CLR 权限后重试。");
            return;
        case Qt::PermissionStatus::Granted:
            break;
        }

        QMicrophonePermission micPerm;
        if (qApp->checkPermission(micPerm) == Qt::PermissionStatus::Undetermined) {
            qApp->requestPermission(micPerm, this, [this](const QPermission &) {
                startRecordingInternal(); // 无论授权结果都继续（无声录制也可以）
            });
            return;
        }

        startRecordingInternal();

    } else {
        // ── 停止录制 ──────────────────────────────────────────
        m_recorder->stop();
        m_camera->stop();
        m_recording = false;

        showPlayerView(); // 切回播放器画面

        m_recordBtn->setText("⏺  开始录制");
        m_recordBtn->setStyleSheet(
            "QPushButton { background-color:#2a1010; border:1px solid #7a0000;"
            "  border-radius:5px; color:#ff7070; font-size:13px; font-weight:bold; }"
            "QPushButton:hover  { background-color:#7a0000; }"
            "QPushButton:pressed{ background-color:#cc0000; }"
        );

        QMessageBox::information(this, "录制完成",
            "视频已保存至：\n" + m_lastSavePath);
    }
}

// ─────────────────────────────────────────────────────────────
//  视频原生尺寸就绪
// ─────────────────────────────────────────────────────────────
void VideoPlayerWidget::onVideoNativeSizeChanged(const QSizeF &size)
{
    if (size.isEmpty()) return;
    m_videoItem->setSize(size);
    m_scene->setSceneRect(QRectF(QPointF(0, 0), size));
    applyMirrorTransform();
    if (!m_mirrored) m_view->refitView();
}

// ─────────────────────────────────────────────────────────────
//  工具：毫秒 → "MM:SS"
// ─────────────────────────────────────────────────────────────
QString VideoPlayerWidget::msToStr(qint64 ms) const
{
    if (ms < 0) return "--:--";
    const int total   = static_cast<int>(ms / 1000);
    return QString("%1:%2")
        .arg(total / 60, 2, 10, QChar('0'))
        .arg(total % 60, 2, 10, QChar('0'));
}
