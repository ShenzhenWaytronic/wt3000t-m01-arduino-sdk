# 唯创知音 WT3000T-M01 Arduino 开发资料包

## 一、概述

### 1. 资料包是做什么的

本资料包面向 **唯创知音 WT3000T-M01 语音合成（TTS）模块**，提供在 Arduino IDE 下完成「接线 → 装库 → 发文本 → 出声」全流程所需的说明、驱动库与示例代码。

资料包**内置 WT3000T 独立驱动库**（`libraries/WT3000T/`），只包含 WT3000T 模块本身所需的代码（同目录下附带其依赖的 `WTSerial` 通信核心），不掺杂其它型号驱动，可直接导入 Arduino IDE 使用。

驱动基于唯创知音开源的 **`WTSerial`** 框架，把 WT3000T 的 TTS 指令封装成简单 API，无需关心底层串口帧协议（`0x7E` 起始、2 字节长度、求和校验、`0xEF` 结束），发送文本即可合成语音。

### 2. 核心功能与特点

| 特性 | 说明 |
| :--- | :--- |
| **在线语音合成** | 直接发送 UTF-8 文本，模块实时合成并播报 |
| **6 种发音人** | 艾佳（女）、艾诚（男）、艾达（男）、艾琪（女）、唐老鸭（效果器）、艾彤（女童声） |
| **语速可调** | `[s0]` ~ `[s10]`，数字越大越快 |
| **音调可调** | `[t0]` ~ `[t10]` |
| **多种文本编码** | UTF-8（推荐）/ GBK / ASCII |
| **支持长文本** | 单次最长约 2000 字节（约 1000 个中文字符），库内部自动分包发送 |
| **节省 RAM** | 支持 `F()` 宏把文本放入 Flash，适合 AVR 等小内存主控 |
| **灵活串口** | 硬件串口 `HardwareSerialAdapter`、软件串口 `SoftwareSerialAdapter`，或自定义 `SerialInterface` |

👉 **[点击查看：开发资料包支持系列芯片选型指南](docs/README.md)** 帮您快速锁定最优方案。

**资料包目录结构**

```
wt3000t-m01-arduino-sdk/
├── README.md / README.en.md      # 中英文说明
├── libraries/WT3000T/            # 内置的 WT3000T 独立驱动库
│   ├── library.properties        # Arduino 库元信息（name=WT3000T, version=1.0.0）
│   ├── keywords.txt              # IDE 语法高亮
│   ├── src/                      # WT3000T 驱动 + WTSerial 通信核心
│   └── examples/                 # Basic / Advanced 示例
├── docs/
│   ├── README.md                 # 模块选型指南
│   └── WT3000T_Protocol.md       # 串口通信协议（帧格式、指令、报文）
├── image.png                     # 官方技术支持渠道
├── wechat-wt.png.jpg             # 技术微信二维码
└── .gitee/ISSUE_TEMPLATE.md      # Issue 模板
```

---

## 二、快速开始

### 1. 硬件准备与接线

**所需材料**

- WT3000T-M01 语音合成模块 × 1
- Arduino UNO / Nano / ESP32 等主控 × 1（示例以 UNO 为例）
- 杜邦线若干、喇叭（模块自带功放则直接接喇叭）

**接线（软件串口示例，占用 D3 / D4）**

| WT3000T-M01 | Arduino UNO | 说明 |
| :--- | :--- | :--- |
| VCC | 5V | 按模块规格供电 |
| GND | GND | **必须共地** |
| RXD | **D4**（Arduino TX） | 模块收，接主控发 |
| TXD | **D3**（Arduino RX） | 模块发，接主控收 |

> ⚠️ **TX/RX 必须交叉连接**：模块 RXD 接主控 TX，模块 TXD 接主控 RX。接反的表现是「完全没反应」或「发送后无声音」。
> ⚠️ 若主控为 3.3V（如 ESP32），请确认模块串口电平是否兼容，必要时做电平转换。

修改引脚只需改示例里的两个宏：

```cpp
#define SOFT_SERIAL_RX 3   // 主控 RX ← 模块 TXD
#define SOFT_SERIAL_TX 4   // 主控 TX → 模块 RXD
```

### 2. 环境搭建 (Arduino IDE)

1. 安装 [Arduino IDE](https://www.arduino.cc/en/software)（1.8.x 或 2.x 均可），并在 `开发板管理器` 中安装对应主控的板级支持包。
2. **安装驱动库**（三选一）：
   - **方式 A（推荐，用本资料包自带的库）**：把 `libraries/WT3000T` 整个文件夹拷到 Arduino 的 `libraries` 目录（Windows 为 `文档\Arduino\libraries\`）；或把该文件夹压缩成 `.zip`，再用 **项目(Sketch) → 加载库(Include Library) → 添加 .ZIP 库(Add .ZIP Library…)** 导入。
   - **方式 B**：从 Gitee 下载完整库压缩包 <https://gitee.com/shenzhenweichuangzhiyindianzi/wt-serial>，用「添加 .ZIP 库」导入。
   - **方式 C**：直接在 Arduino IDE 的库管理器中搜索安装《如已发布》。若无，请走方式 A 或 B。
3. 装好后可在 **文件 → 示例** 中找到 `WT3000T` 相关示例，说明安装成功。
4. 打开本资料包 `libraries/WT3000T/examples/` 下的示例，选择开发板与端口，点击上传。

> 若 IDE 提示「Multiple libraries were found for WTSerial.h」，说明你同时装了多个包含 `WTSerial.h` 的库，保留一个即可。

### 3. 基本使用示例

最小可运行代码（软件串口，D3/D4）：

```cpp
#include <Arduino.h>
#include <WTSerial.h>
#include <WT3000T.h>

#define SOFT_SERIAL_RX 3   // 主控 RX ← 模块 TXD
#define SOFT_SERIAL_TX 4   // 主控 TX → 模块 RXD

SoftwareSerialAdapter adapter(SOFT_SERIAL_RX, SOFT_SERIAL_TX);
WT3000T tts(adapter);

void setup() {
    Serial.begin(115200);        // 调试用，与模块无关

    tts.begin(115200);           // 模块串口波特率，按模块实际配置修改
    tts.WT3000T_TTS_SetCoder(WT3000T_TTS_UTF8);   // 文本编码，推荐 UTF-8
    tts.WT3000T_TTS_SetVolume(20);                // 音量 0~30

    delay(500);                  // 等待模块上电稳定
}

void loop() {
    tts.WT3000T_TTS_Trans("你好，欢迎使用唯创知音 WT3000T 语音合成模块");
    delay(5000);                 // 播报完再发下一句
}
```

**要改哪里**

- 换引脚 → 改 `SOFT_SERIAL_RX` / `SOFT_SERIAL_TX`
- 换波特率 → 改 `tts.begin(...)`
- 换声音/语速/音调 → 在文本前拼接标签，见下面「进阶配置」
- 换内容 → 改 `WT3000T_TTS_Trans("...")` 里的字符串

完整示例见库内：

- `libraries/WT3000T/examples/WT3000T_Basic/WT3000T_Basic.ino` —— 最简合成
- `libraries/WT3000T/examples/WT3000T_Advanced/WT3000T_Advanced.ino` —— 发音人 / 语速 / 音调 / 音量 / Flash 文本

### 4. 进阶配置说明

**① 调整波特率**

```cpp
tts.begin(115200);   // 常见取值：9600 / 115200
```

> 本资料包协议文档与官方上位机工具的默认值为 **115200 8N1**。若你手上的模块出厂为 9600，请把参数改成 9600；波特率不匹配的典型现象是「完全没声音」或「偶发乱码」。

**② 发音人 / 语速 / 音调标签**

```cpp
// 标签可以直接拼接在文本前面，库已提供同名宏
tts.WT3000T_TTS_Trans(_STREAMER_AIDA_ + _SPEED_5_ + _TONE_5_ + String("你好"));
```

| 类别 | 宏 | 实际标签 |
| :--- | :--- | :--- |
| 发音人 | `_STREAMER_AIJIA_` / `_STREAMER_AICHEN_` / `_STREAMER_AIDA_` / `_STREAMER_AIQI_` / `_STREAMER_TANGLAOYA_` / `_STREAMER_AITONG_` | `[m3]` / `[m51]` / `[m52]` / `[m53]` / `[m54]` / `[m55]` |
| 语速 | `_SPEED_0_` ~ `_SPEED_10_` | `[s0]` ~ `[s10]` |
| 音调 | `_TONE_0_` ~ `_TONE_10_` | `[t0]` ~ `[t10]` |

**③ 使用 Flash 字符串节省 RAM**

```cpp
tts.WT3000T_TTS_Trans(F("这是一段存放在 Flash 中的文本"));
```

**④ 自定义帧格式**

WT3000T 默认已使用「2 字节长度 + 求和校验」，一般无需修改。若需对接其它帧格式：

```cpp
tts.setFrameFormat(WT_SERIAL_LEN_2BYTE, WT_SERIAL_VERIFY_SUM);
tts.setFrameFormat(WT_SERIAL_LEN_1BYTE, WT_SERIAL_VERIFY_CRC32);  // 另一组可选配置
```

**⑤ 带确认 / 带重发的发送**

需要确保指令被模块收到时，可使用基类提供的可靠发送：

```cpp
uint8_t expectedAck[] = {0x01, 0x00};
tts.sendWithRetry(data, len, expectedAck, sizeof(expectedAck), /*retries=*/3, /*interval=*/500);
tts.sendWithAck(data, len, expectedAck, sizeof(expectedAck), /*timeout=*/1000);
```

**⑥ 长文本**

单次发送最长约 2000 字节（约 1000 个中文字符），库会自动按每包 255 字节分包。超过上限请拆成多次发送。

**⑦ 改用硬件串口**

```cpp
HardwareSerialAdapter adapter(Serial1);   // UNO 无 Serial1，Mega/ESP32 等可用
WT3000T tts(adapter);
```

---

## 三、常见问题与解决方案

### 1. 常见问题排查

| 现象 | 可能原因 | 排查方法 |
| :--- | :--- | :--- |
| **完全没有声音** | 接线 TX/RX 接反；未共地；模块未上电；波特率不匹配 | 交换 TX/RX 试一次；万用表确认 VCC/GND；核对 `tts.begin()` 波特率 |
| **播报乱码 / 断续** | 文本编码与 `SetCoder` 不一致；波特率偏差；软件串口速率过高 | 统一使用 UTF-8；降低波特率到 9600 验证；软件串口建议 ≤ 38400 |
| **只播报第一句就没反应** | 发送过快，上一句未播完就继续发 | 两句之间加 `delay(3000)` 以上；或用模块 BUSY 脚判断 |
| **编译报错 `WTSerial.h: No such file`** | 库未安装或装错目录 | 用「添加 .ZIP 库」重装；确认 `文档\Arduino\libraries` 下存在 `WT3000T` 文件夹 |
| **`Multiple libraries were found`** | 同时装了多个含 `WTSerial.h` 的库 | 只保留一个库（删除多余的那个） |
| **音量宏无效** | 音量范围是 0~30，超出被忽略 | 改为 `WT3000T_TTS_SetVolume(0~30)` |
| **UNO 上与 `Serial` 冲突** | 软件串口与调试串口引脚/时序冲突 | 换用其它引脚；或调试信息分时打印 |

> 更细的协议层排查（帧结构、校验和、示例报文）见 [docs/WT3000T_Protocol.md](docs/WT3000T_Protocol.md)。

### 2. 寻求官方协助

如果你遇到的问题不在上述列表中，请前往 `Issues` 提交问题。为了方便 FAE 工程师快速解答，**请按以下格式提交**：
- **模块型号**：
- **主控环境**：
- **接线照片**：
- **问题描述/代码截图**：

> 本仓库已配置 Issue 模板（`.gitee/ISSUE_TEMPLATE.md`），新建 Issue 时会自动带出上述字段，按提示填写即可。

---

## 四、获取支持与我们联系

### 1. 官方技术支持与采购
如需获取一对一技术指导、申请测试样品或商务采购，请通过以下方式找到我们：

| 渠道 | 账号 | 状态 |
| :--- | :--- | :--- |
| 微信 | WT18988785945 | ✅ 正常使用中 |

| 淘宝店铺 |👉 [点击购买样品](https://item.taobao.com/item.htm?ft=t&id=849488329174&spm=a21dvs.23580594.0.0.4fee2c1b2ngy0I) | 🛒 官方直营 |

<p align="left">
  <img src="image.png" alt="唯创知音技术支持渠道" width="360">
</p>

**扫码添加技术微信**

<p align="left">
  <img src="wechat-wt.png.jpg" alt="唯创知音Arduino模块 技术微信二维码" width="220">
</p>

---

## 五、修订记录

| 版本 | 日期 | 说明 |
| :--- | :--- | :--- |
| 1.0.0 | 2026-11 | 首次发布：内置 WT3000T 独立驱动库，补齐文档、选型指南、协议文档与两个可编译示例 |
