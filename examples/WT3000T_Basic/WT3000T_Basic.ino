/**
 * @file WT3000T_Basic.ino
 * @brief WT3000T-M01 最简语音合成示例 / Minimal TTS example
 *
 * 接线 / Wiring:
 *   模块 VCC -> 5V
 *   模块 GND -> GND
 *   模块 TXD -> D3 (主控 RX)
 *   模块 RXD -> D4 (主控 TX)
 *
 * 依赖 / Requires: WTSerial + WT3000T 库
 */
#include <Arduino.h>
#include <WTSerial.h>
#include <WT3000T.h>

#define SOFT_SERIAL_RX 3   // 主控 RX <- 模块 TXD / MCU RX <- module TXD
#define SOFT_SERIAL_TX 4   // 主控 TX -> 模块 RXD / MCU TX -> module RXD
#define MODULE_BAUD    115200   // 若模块为 9600，改成 9600 / use 9600 if your module ships at 9600

SoftwareSerialAdapter adapter(SOFT_SERIAL_RX, SOFT_SERIAL_TX);
WT3000T tts(adapter);

void setup() {
    Serial.begin(115200);   // 调试串口，与模块无关 / debug port only

    tts.begin(MODULE_BAUD);
    tts.WT3000T_TTS_SetCoder(WT3000T_TTS_UTF8);   // 文本编码 / text encoding
    tts.WT3000T_TTS_SetVolume(20);                // 音量 0~30 / volume 0-30

    delay(500);   // 等待模块上电稳定 / let the module settle
    Serial.println("WT3000T ready.");
}

void loop() {
    tts.WT3000T_TTS_Trans("你好，欢迎使用唯创知音 WT3000T 语音合成模块");
    delay(5000);   // 等播报结束再发下一句 / wait for playback to finish

    tts.WT3000T_TTS_Trans(F("This text is stored in Flash to save RAM"));
    delay(5000);
}
