#pragma once

#include <QWidget>
#include <QStackedWidget>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsVideoItem>
#include <QVideoWidget>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QAudioDevice>
#include <QMediaDevices>
#include <QCamera>
#include <QMediaCaptureSession>
#include <QMediaRecorder>
#include <QMediaFormat>
#include <QPermission>
#include <QSlider>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QSpinBox>
#include <QTimer>
#include <QGroupBox>

// ─────────────────────────────────────────────────────────────────────────────
//  VideoView — 自定义 QGraphicsView
//  · 点击任意区域 → 发射 clicked() 信号（播放/暂停）
//  · 窗口尺寸变化时自动 fitInView，保持视频比例
// ─────────────────────────────────────────────────────────────────────────────
class VideoView : public QGraphicsView
{
    Q_OBJECT
public:
    explicit VideoView(QWidget *parent = nullptr);
    void setVideoItem(QGraphicsVideoItem *item);
    void refitView();

signals:
    void clicked();

protected:
    void resizeEvent(QResizeEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    QGraphicsVideoItem *m_videoItem = nullptr;
};

// ─────────────────────────────────────────────────────────────────────────────
//  VideoPlayerWidget — 完整播放器控件
// ─────────────────────────────────────────────────────────────────────────────
class VideoPlayerWidget : public QWidget
{
    Q_OBJECT
public:
    explicit VideoPlayerWidget(const QString &title,
                               bool withRecorder = false,
                               QWidget *parent   = nullptr);
    ~VideoPlayerWidget() override;

    void setAudioDevice(const QAudioDevice &device);

private slots:
    void onPlayPause();
    void onProgressSliderPressed();
    void onProgressSliderReleased();
    void onProgressSliderMoved(int value);
    void onPositionChanged(qint64 pos);
    void onDurationChanged(qint64 dur);
    void onSpeedSliderChanged(int val);
    void onSpeedEditFinished();
    void onMirrorToggled();
    void onImport();
    void onSetA();
    void onSetB();
    void onToggleABLoop();
    void checkABLoop();
    void onRecord();
    void startRecordingInternal();
    void onPlaybackStateChanged(QMediaPlayer::PlaybackState state);
    void onVideoNativeSizeChanged(const QSizeF &size);

private:
    void buildUI(const QString &title, bool withRecorder);
    void applyMirrorTransform();
    void updateABLabel();
    void showCameraPreview();   // 切换到摄像头画面
    void showPlayerView();      // 切换回播放器画面
    QString msToStr(qint64 ms) const;

    // ── 核心媒体组件 ──────────────────────────────────────────
    QMediaPlayer       *m_player;
    QAudioOutput       *m_audioOutput;
    QGraphicsScene     *m_scene;
    VideoView          *m_view;
    QGraphicsVideoItem *m_videoItem;

    // ── 显示区域：QStackedWidget 切换播放器 / 摄像头预览 ───────
    QStackedWidget *m_displayStack = nullptr; // index 0=播放器, 1=摄像头
    QVideoWidget   *m_cameraWidget = nullptr; // 摄像头预览（仅右侧）

    // ── 进度控制 ──────────────────────────────────────────────
    QSlider *m_progressSlider;
    QLabel  *m_timeLabel;
    bool     m_sliderDragging = false;

    // ── 基础控制按钮 ──────────────────────────────────────────
    QPushButton *m_playPauseBtn;
    QPushButton *m_importBtn;

    // ── 倍速控制 ──────────────────────────────────────────────
    QSlider   *m_speedSlider;
    QLineEdit *m_speedEdit;

    // ── 镜像翻转 ──────────────────────────────────────────────
    QPushButton *m_mirrorBtn;
    bool         m_mirrored = false;

    // ── AB 循环 ───────────────────────────────────────────────
    QPushButton *m_setABtn;
    QPushButton *m_setBBtn;
    QSpinBox    *m_loopCountSpin;
    QPushButton *m_abToggleBtn;
    QLabel      *m_abInfoLabel;
    QTimer      *m_abTimer;
    qint64  m_aPoint    = -1;
    qint64  m_bPoint    = -1;
    bool    m_abEnabled = false;
    int     m_loopsLeft = 0;

    // ── 摄像头录制（右侧专用） ─────────────────────────────────
    QCamera              *m_camera    = nullptr;
    QMediaCaptureSession *m_capture   = nullptr;
    QMediaRecorder       *m_recorder  = nullptr;
    QPushButton          *m_recordBtn = nullptr;
    bool                  m_recording = false;
    QString               m_lastSavePath;
};
