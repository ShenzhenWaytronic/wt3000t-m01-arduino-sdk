# 唯创知音 Arduino 模块选型指南

本页帮助你在唯创知音的 Arduino 模块系列中快速选出合适的型号。所有模块均可用同一套 `WTSerial` 通信框架驱动，接口风格一致。

## 一、按需求快速定位

| 你的需求 | 推荐型号 | 说明 |
| :--- | :--- | :--- |
| **让设备「说出」任意文字** | **WT3000T / WT3000T-M01** | 在线 TTS 语音合成，发文本即播报，无需预先录音 |
| 播放固定的音乐 / 提示音 | WT2003H | MP3 音频播放，按文件名或序号点播 |
| 蓝牙音频、录音、电话功能 | WT2605C | 蓝牙音频播放 + 录音 + AT 指令控制 |
| 测距离 / 避障 / 接近感应 | WT4203A | dToF 激光测距，串口读取距离值 |
| 离线语音识别 / 语音唤醒 | WTK6900 | 本地关键词识别，无需联网 |

> 一句话选型：**要「说话」选 WT3000T**；要「放歌」选 WT2003H；要「蓝牙/录音」选 WT2605C；要「测距」选 WT4203A；要「听懂人话」选 WTK6900。

## 二、模块对照

| 型号 | 核心功能 | 通信方式 | 典型指令 | 对应库 / 示例 |
| :--- | :--- | :--- | :--- | :--- |
| **WT3000T-M01** | TTS 语音合成 | UART | `WT3000T_TTS_Trans()`、`SetCoder()`、`SetVolume()` | 本资料包 · `WT3000T` 库 |
| WT2003H | MP3 音频播放 | UART | `playFileByIndexNumber()`、`playFileName()`、`setVolume()` | `WT2003H` 库 · `ExampleForWT2003H` |
| WT2605C | 蓝牙音频 / 录音 / AT 控制 | UART | `playByIndex()`、`setVolume()`、`bleOn()`、`asrOn()` | `WT2605C` 库 · `ExampleForWT2605C` |
| WT4203A | dToF 测距 | UART | `queryDistance()`、`setTriggerDistance()`、`setWorkMode()` | `WT4203A` 库 · `ExampleForWT4203A` |
| WTK6900 | 离线语音识别 | UART | 识别结果上报（配合 `WTK6900Local`） | `WTK6900Local` · `ExampleForWTK6900` |

## 三、共同点

- **同一套通信框架**：全部基于 `WTSerial`（`SerialInterface` 抽象 + 三种通信模式：只发不收 / 阻塞确认 / 带重发）。
- **同一套接线习惯**：模块 `TXD → 主控 RX`，模块 `RXD ← 主控 TX`，必须共地。
- **同一套安装方式**：Arduino IDE「添加 .ZIP 库」，或拷贝到 `libraries` 目录。
- **均支持多种串口**：硬件串口、软件串口（`SoftwareSerial`）、自定义 `SerialInterface`。

## 四、获取其它型号资料包

本仓库为 **WT3000T-M01** 专用资料包。其它型号的 Arduino 资料包与驱动库请通过以下方式获取：

- 驱动库与示例：<https://gitee.com/shenzhenweichuangzhiyindianzi/wt-serial>
- 技术微信：**WT18988785945**（也可扫 [README](../README.md) 中的二维码）
- 或在 Issues 中留言注明所需型号，FAE 会提供对应资料。

---

> 返回：[WT3000T-M01 开发资料包主页](../README.md)
