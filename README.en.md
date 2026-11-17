# Waytronic WT3000T-M01 Arduino SDK

English | [简体中文](README.md)

## 1. Overview

### 1.1 What this SDK is for

This SDK covers the **Waytronic WT3000T-M01 text-to-speech (TTS) module**: wiring, library installation, text synthesis and troubleshooting on Arduino IDE.

It **bundles the standalone WT3000T driver library** at `libraries/WT3000T/`. That library contains only what the WT3000T needs (plus its `WTSerial` communication core) — no drivers for other modules — so it can be imported into Arduino IDE as-is.

The driver is built on Waytronic's open-source **`WTSerial`** framework, which wraps the WT3000T TTS commands into a simple API. You do not need to handle the raw serial frame (0x7E start byte, 2-byte length, sum check, 0xEF end byte) — just send text.

### 1.2 Features

| Feature | Description |
| :--- | :--- |
| **Real-time TTS** | Send UTF-8 text; the module synthesizes and speaks it |
| **6 voices** | Aijia (female), Aicheng (male), Aida (male), Aiqi (female), Tang Laoya (effect), Aitong (girl) |
| **Adjustable speed** | `[s0]` – `[s10]` |
| **Adjustable pitch** | `[t0]` – `[t10]` |
| **Encodings** | UTF-8 (recommended) / GBK / ASCII |
| **Long text** | Up to ~2000 bytes (~1000 Chinese characters) per call, auto-split into packets |
| **RAM saving** | `F()` macro keeps text in Flash (helpful on AVR) |
| **Flexible serial** | Hardware serial, software serial, or a custom `SerialInterface` |

👉 **[Selection guide for the supported chip/module series](docs/README.md)**

**Package layout**

```
wt3000t-m01-arduino-sdk/
├── README.md / README.en.md      # Chinese / English docs
├── libraries/WT3000T/            # bundled standalone WT3000T library
│   ├── library.properties        # Arduino metadata (name=WT3000T, version=1.0.0)
│   ├── keywords.txt              # IDE syntax highlighting
│   ├── src/                      # WT3000T driver + WTSerial core
│   └── examples/                 # Basic / Advanced sketches
├── docs/
│   ├── README.md                 # module selection guide
│   └── WT3000T_Protocol.md       # serial protocol (frames, commands, samples)
├── image.png                     # official support channels
├── wechat-wt.png.jpg             # technical WeChat QR
└── .gitee/ISSUE_TEMPLATE.md      # issue template
```

---

## 2. Getting started

### 2.1 Hardware and wiring

**Bill of materials**

- WT3000T-M01 module × 1
- Arduino UNO / Nano / ESP32 × 1 (UNO used in examples)
- Jumper wires; a speaker if the module has no on-board amplifier

**Wiring (software serial example, D3 / D4)**

| WT3000T-M01 | Arduino UNO | Note |
| :--- | :--- | :--- |
| VCC | 5V | Per module rating |
| GND | GND | **Common ground required** |
| RXD | **D4** (Arduino TX) | Module RX ← MCU TX |
| TXD | **D3** (Arduino RX) | Module TX → MCU RX |

> ⚠️ **TX/RX must cross over.** Module RXD goes to MCU TX and module TXD goes to MCU RX. Swapping them is the most common cause of "no response / no sound".
> ⚠️ On 3.3V boards (ESP32 etc.), check the module's serial voltage level and use a level shifter if needed.

Change pins by editing the two macros:

```cpp
#define SOFT_SERIAL_RX 3   // MCU RX ← module TXD
#define SOFT_SERIAL_TX 4   // MCU TX → module RXD
```

### 2.2 Environment setup (Arduino IDE)

1. Install [Arduino IDE](https://www.arduino.cc/en/software) (1.8.x or 2.x) and the board package for your MCU.
2. **Install the driver library** (pick one):
   - **Option A (recommended — use the bundled library)**: copy `libraries/WT3000T` into Arduino's `libraries` directory (e.g. `Documents/Arduino/libraries`); or zip that folder and use **Sketch → Include Library → Add .ZIP Library…**.
   - **Option B**: download the full library archive from <https://gitee.com/shenzhenweichuangzhiyindianzi/wt-serial> and use "Add .ZIP Library".
   - **Option C**: search for the library in Arduino's Library Manager (if published); otherwise use A or B.
3. After installation the `WT3000T` examples should appear under **File → Examples**.
4. Open a sketch under `libraries/WT3000T/examples/` in this package, select board and port, then upload.

> If the IDE reports "Multiple libraries were found for WTSerial.h", more than one installed library provides `WTSerial.h`. Keep only one.

### 2.3 Minimal working example

```cpp
#include <Arduino.h>
#include <WTSerial.h>
#include <WT3000T.h>

#define SOFT_SERIAL_RX 3   // MCU RX ← module TXD
#define SOFT_SERIAL_TX 4   // MCU TX → module RXD

SoftwareSerialAdapter adapter(SOFT_SERIAL_RX, SOFT_SERIAL_TX);
WT3000T tts(adapter);

void setup() {
    Serial.begin(115200);          // debug port only

    tts.begin(115200);             // module baud rate
    tts.WT3000T_TTS_SetCoder(WT3000T_TTS_UTF8);
    tts.WT3000T_TTS_SetVolume(20); // volume 0-30

    delay(500);                    // let the module settle
}

void loop() {
    tts.WT3000T_TTS_Trans("Hello, this is a WT3000T text-to-speech demo");
    delay(5000);
}
```

Full sketches bundled in the library:

- `libraries/WT3000T/examples/WT3000T_Basic/WT3000T_Basic.ino` — minimal synthesis
- `libraries/WT3000T/examples/WT3000T_Advanced/WT3000T_Advanced.ino` — voice / speed / pitch / volume / Flash text

### 2.4 Advanced configuration

**Baud rate**

```cpp
tts.begin(115200);   // common values: 9600 / 115200
```

> The protocol document and the official PC tool default to **115200 8N1**. If your module ships at 9600, pass 9600 instead. A baud mismatch typically shows up as silence or occasional garbage.

**Voice / speed / pitch tags**

```cpp
tts.WT3000T_TTS_Trans(_STREAMER_AIDA_ + _SPEED_5_ + _TONE_5_ + String("Hello"));
```

| Group | Macros | Raw tags |
| :--- | :--- | :--- |
| Voices | `_STREAMER_AIJIA_` / `_STREAMER_AICHEN_` / `_STREAMER_AIDA_` / `_STREAMER_AIQI_` / `_STREAMER_TANGLAOYA_` / `_STREAMER_AITONG_` | `[m3]` / `[m51]` / `[m52]` / `[m53]` / `[m54]` / `[m55]` |
| Speed | `_SPEED_0_` – `_SPEED_10_` | `[s0]` – `[s10]` |
| Pitch | `_TONE_0_` – `_TONE_10_` | `[t0]` – `[t10]` |

**Flash strings**

```cpp
tts.WT3000T_TTS_Trans(F("This text lives in Flash, saving RAM"));
```

**Frame format** — WT3000T already defaults to 2-byte length + sum check:

```cpp
tts.setFrameFormat(WT_SERIAL_LEN_2BYTE, WT_SERIAL_VERIFY_SUM);
tts.setFrameFormat(WT_SERIAL_LEN_1BYTE, WT_SERIAL_VERIFY_CRC32);
```

**Acknowledged / retried sending**

```cpp
uint8_t expectedAck[] = {0x01, 0x00};
tts.sendWithRetry(data, len, expectedAck, sizeof(expectedAck), 3, 500);
tts.sendWithAck(data, len, expectedAck, sizeof(expectedAck), 1000);
```

**Long text** — up to ~2000 bytes (~1000 Chinese characters) per call; the driver splits into 255-byte packets automatically.

**Hardware serial**

```cpp
HardwareSerialAdapter adapter(Serial1);   // not on UNO; Mega/ESP32 etc.
WT3000T tts(adapter);
```

---

## 3. FAQ

| Symptom | Likely cause | What to check |
| :--- | :--- | :--- |
| **No sound at all** | TX/RX swapped, no common ground, module unpowered, wrong baud | Swap TX/RX once; verify VCC/GND; match `tts.begin()` |
| **Garbled or broken speech** | Encoding mismatch, baud drift, software serial too fast | Use UTF-8 consistently; try 9600; keep software serial ≤ 38400 |
| **Only the first phrase plays** | Sending faster than playback | Add `delay(3000)` between calls, or watch the BUSY pin |
| **`WTSerial.h: No such file`** | Library not installed / wrong folder | Reinstall via "Add .ZIP Library"; check `Documents/Arduino/libraries/WT3000T` exists |
| **`Multiple libraries were found`** | Several libraries provide `WTSerial.h` | Remove all but one |

Not listed here? Open an **Issue**. This repository ships an issue template (`.gitee/ISSUE_TEMPLATE.md`) that asks for module model, MCU environment, wiring photo and description.

---

## 4. Support and contact

| Channel | Account | Status |
| :--- | :--- | :--- |
| WeChat | WT18988785945 | ✅ Active |

| Shop | 👉 [Buy samples](https://item.taobao.com/item.htm?ft=t&id=849488329174&spm=a21dvs.23580594.0.0.4fee2c1b2ngy0I) | 🛒 Official store |

<p align="left">
  <img src="image.png" alt="Waytronic support channels" width="360">
</p>

**Scan to add our technical WeChat**

<p align="left">
  <img src="wechat-wt.png.jpg" alt="Waytronic Arduino module support WeChat QR" width="220">
</p>
