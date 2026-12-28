# WT3000T Voice Synthesis Module Communication Protocol

## 1. Frame Format

The WT3000T communicates using the WTSerial frame format:

```
+------------------+------------------+------------------+-----------+------------------+
|   Start Byte     |      Length      |    Data Field    | Checksum  |     End Byte     |
|      0x7E        | 2 bytes (MSB first)|    N bytes     |  1 byte   |      0xEF        |
+------------------+------------------+------------------+-----------+------------------+
```

**Notes**:
- Length = Number of bytes in the data field
- Checksum = Sum of all bytes in the data field (lower 8 bits only)

---

## 2. Module Packet Header

Each data frame contains a 3-byte module packet header:

| Byte | Value | Description |
|------|------|-------------|
| 1    | 0x01 | Sequence Number |
| 2    | 0x00 | Acknowledgment Flag |
| 3    | 0x03 | Data Frame Source |

---

## 3. TTS Text Transmission

### 3.1 Packet Format

```
+------------------+------------------+------------------+
|  Packet Header   |      Length      |       Data       |
|      0x03        |      0xE8        |     N bytes      |
+------------------+------------------+------------------+
```

**Notes**:
- Packet header 0x03 0xE8 indicates a TTS packet
- The length byte indicates the number of subsequent data bytes
- Up to 255 bytes of data per packet
- Long text is split into multiple packets for transmission

### 3.2 TTS Transmission Example

Sending text "你好" (UTF-8):

```
7E 00 09 01 00 03 03 E8 06 E5 A5 BD E5 BD 93 EF
|   |   |   |   |   |   |   |   |   |
|   |   |   |   |   |   |   |   |   +-- End Byte
|   |   |   |   |   |   |   |   +------ "你" (UTF-8)
|   |   |   |   |   |   |   +---------- "好" (UTF-8)
|   |   |   |   |   |   +------------ Packet Header 0x03 0xE8
|   |   |   |   |   +---------------- Module Packet Header
|   |   |   |   +-------------------- Checksum
|   |   |   +------------------------ Length = 9
|   |   +---------------------------- Start Byte
+------------------------------------ Start Byte
```

### 3.3 Common Control Tags

Control tags can be embedded in the text to adjust pronunciation effects:

| Tag Format | Function | Example |
|------------|----------|---------|
| `[m3]` | Aijia (Female) | `[m3]Hello` |
| `[m51]` | Aicheng (Male) | `[m51]Hello` |
| `[m52]` | Aida (Male) | `[m52]Hello` |
| `[m53]` | Aiqi (Female) | `[m53]Hello` |
| `[m54]` | Tanglaoya (Sound Effect) | `[m54]Hello` |
| `[m55]` | Aitong (Female Child) | `[m55]Hello` |
| `[s0]`~`[s10]` | Speech Rate Adjustment | `[s5]Normal speech rate` |
| `[t0]`~`[t10]` | Tone Adjustment | `[t5]Normal tone` |

---

## 4. Configuration Commands

### 4.1 Set Encoding Format

| Command | Byte | Description |
|---------|------|-------------|
| Function Code | 0x03 0xEF | Set encoding format |
| Data Length | 0x01 | 1 byte of data |
| Encoding Type | 0x01/0x02/0x06 | ASCII/GBK/UTF-8 |

**Transmission format**:
```
7E 00 07 01 00 03 03 EF 01 06 XX EF
                    |   |   |   |
                    |   |   |   +----- Encoding type
                    |   |   +--------- Data length
                    |   +------------- Function code
                    +----------------- Module packet header
```

### 4.2 Set Volume

| Command | Byte | Description |
|---------|------|-------------|
| Function Code | 0x00 0xCC | Set volume |
| Data Length | 0x01 | 1 byte of data |
| Volume Value | 0x00~0x1E | Range 0-30 |

**Transmission format**:
```
7E 00 08 01 00 03 00 CC 01 XX XX EF
                    |   |   |
                    |   |   +------- Volume value
                    |   +----------- Data length
                    +--------------- Function code
```

---

## 5. Driver Usage Example

### 5.1 Basic Usage

```cpp
#include <SoftwareSerial.h>
#include "WTSerial.h"
#include "WT3000T.h"

#define RX_PIN 10
#define TX_PIN 11

SoftwareSerialAdapter softSerial(RX_PIN, TX_PIN);
WT3000T tts(softSerial);

void setup() {
    Serial.begin(115200);
    tts.begin(115200);

    // Set encoding format (default: UTF-8)
    tts.WT3000T_TTS_SetCoder(WT3000T_TTS_UTF8);

    // Set volume (0-30)
    tts.WT3000T_TTS_SetVolume(20);
}

void loop() {
    // Send TTS text (RAM string)
    tts.WT3000T_TTS_Trans("Hello world");

    // Use control tags
    tts.WT3000T_TTS_Trans("[m51]I am male[m3]I am female");

    delay(3000);
}
```

### 5.2 Use Flash Strings to Save RAM

```cpp
// Use the F() macro to store strings in Flash
tts.WT3000T_TTS_Trans(F("Hello world"));

// Combined usage
tts.WT3000T_TTS_Trans(F("[m51]Current temperature is "));
tts.WT3000T_TTS_Trans(String(25));  // Variable values require RAM
tts.WT3000T_TTS_Trans(F(" degrees"));
```

---

## 6. FAQ

### 6.1 Garbled Text
- Check whether the encoding format setting matches the text encoding
- UTF-8 encoding: Recommended
- GBK encoding: Suitable for Chinese Windows environments

### 6.2 No Audio Output
- Check whether the wiring is correct
- Confirm the volume setting is not 0
- Check whether the module is powered on

### 6.3 Transmission Interval
- A transmission interval of 100ms or more is recommended after each transmission
- The driver includes an internal 20ms delay
