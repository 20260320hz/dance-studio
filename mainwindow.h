#pragma once

#include <QMainWindow>
#include <QComboBox>
#include <QMediaDevices>
#include <QStackedWidget>
#include <QPushButton>
#include <QList>
#include <QScrollArea>
#include <QSize>
#include <QPoint>
#include <QEvent>
#include "videoplayerwidget.h"

/**
 * MainWindow - 应用主窗口
 *
 * 功能：
 *  - 左右并列展示示例视频框和练习视频框
 *  - 顶部工具栏提供全局音频设备选择（蓝牙耳机适配）
 *  - 监听系统音频设备变化（蓝牙连接/断开自动刷新）
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() = default;

private slots:
    /** 刷新音频设备下拉列表（系统设备变化时触发） */
    void refreshAudioDevices();
    /** 用户切换音频设备时，同步更新双视频框的音频输出 */
    void onAudioDeviceChanged(int index);
    void onSwitchToTrainingMode();
    void onSwitchToFollowMode();

private:
    bool event(QEvent *event) override;
    void setupUI();
    void applyGlobalStyle();
    void setModeButtonState(bool trainingActive);
    void applyZoom(double zoomFactor, const QPoint &viewportPos);

    VideoPlayerWidget *m_trainingPlayer;     // 训练模式：单视频框
    VideoPlayerWidget *m_followLeftPlayer;   // 跟练模式：左视频框
    VideoPlayerWidget *m_followRightPlayer;  // 跟练模式：右视频框
    QComboBox         *m_audioDeviceCombo;
    QMediaDevices     *m_mediaDevices;       // 用于监听设备变化信号
    QPushButton       *m_trainingModeBtn;
    QPushButton       *m_followModeBtn;
    QStackedWidget    *m_modeStack;
    QScrollArea       *m_scrollArea;
    QWidget           *m_contentWidget;
    QSize              m_baseContentSize;
    double             m_zoomFactor = 1.0;
    QList<VideoPlayerWidget*> m_allPlayers;
};
