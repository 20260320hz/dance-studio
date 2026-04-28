# DS-CLR 舞蹈房助手

基于 **Qt 6 + C++17** 开发的 macOS 桌面双视频播放助手。

---

## 功能一览

| 功能 | 说明 |
|------|------|
| 双视频并列 | 左侧【示例视频】/ 右侧【练习视频】，完全独立 |
| 点击控制 | 点击视频区域任意位置即可播放/暂停 |
| 独立进度条 | 每个视频框各自的拖动进度条 + 时间显示 |
| 精准倍速 | 滑块 0.01x～2.00x，也可直接输入数字（如 1.67）后回车 |
| 蓝牙音频 | 顶部音频设备下拉框，连接蓝牙耳机后选择即可 |
| 镜像翻转 | 一键水平镜像，独立控制 |
| AB 循环 | 设置 A/B 点 + 循环次数（0 = 无限），独立控制 |
| 视频导入 | 支持 MP4 / MOV / AVI / MKV / M4V |
| 摄像头录制 | 右侧练习框下方，一键录制并自动保存至 `~/Movies/` |

---

## 环境要求

- **macOS 11.0+**（Big Sur 及以上）
- **Qt 6.4+**（需包含 `Multimedia` 和 `MultimediaWidgets` 模块）
- **Xcode 13+** / Apple Clang（C++17 支持）

---

## 构建步骤

### 方法一：Qt Creator（推荐）

1. 安装 [Qt 6](https://www.qt.io/download)，确保安装时勾选 **Qt Multimedia** 模块
2. 用 Qt Creator 打开 `DS-CLR.pro`
3. 选择 macOS Kit，点击 **运行（▶）**

### 方法二：命令行

```bash
# 进入项目目录
cd /path/to/ds-cur

# 生成 Makefile（确保 qmake 来自 Qt 6）
qmake DS-CLR.pro

# 编译
make -j$(sysctl -n hw.logicalcpu)

# 运行
open DS-CLR.app
```

> 如果系统安装了多个 Qt 版本，请使用 Qt 6 的完整路径，例如：
> ```bash
> /usr/local/Qt/6.x.x/macos/bin/qmake DS-CLR.pro
> ```

---

## 摄像头 / 麦克风权限

首次运行时 macOS 会弹出权限请求对话框，请点击"好"授权。

若未出现对话框但功能异常，请前往：
**系统设置 → 隐私与安全性 → 摄像头 / 麦克风** → 手动开启 DS-CLR 权限。

---

## 蓝牙音频使用说明

1. 在 macOS 系统蓝牙设置中连接耳机
2. 连接后 DS-CLR 顶部「音频输出」下拉框会自动刷新
3. 从下拉框选择蓝牙设备，双视频框的声音立即路由至蓝牙耳机

---

## 项目结构

```
ds-cur/
├── DS-CLR.pro           # qmake 项目配置
├── Info.plist           # macOS Bundle 配置（权限声明）
├── main.cpp             # 程序入口
├── mainwindow.h/.cpp    # 主窗口（双框布局 + 全局音频选择）
├── videoplayerwidget.h/.cpp  # 核心播放器组件（所有功能实现）
└── README.md
```

---

## 常见问题

**Q: 编译时报 `QGraphicsVideoItem` 找不到？**  
A: 确保 `.pro` 中有 `QT += multimediawidgets`，且安装了 Qt Multimedia 模块。

**Q: 视频播放没有声音？**  
A: 检查顶部音频设备下拉框是否选中正确设备；macOS 静音状态下也不会有声音。

**Q: 录制的视频保存在哪里？**  
A: `~/Movies/` 文件夹，文件名格式为 `DS-CLR_yyyyMMdd_HHmmss.mp4`。

**Q: 镜像翻转后视频显示不全？**  
A: 调整窗口大小后视频会自动重新适配；也可拖拽窗口边缘触发重绘。
