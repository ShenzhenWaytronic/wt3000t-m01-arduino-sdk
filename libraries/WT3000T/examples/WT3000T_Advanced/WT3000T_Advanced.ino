/**
 * @file WT3000T_Advanced.ino
 * @brief WT3000T-M01 进阶示例：发音人 / 语速 / 音调 / 音量 / Flash 文本
 *        Advanced demo: voice, speed, pitch, volume and Flash strings
 *
 * 接线 / Wiring:
 *   模块 VCC -> 5V
 *   模块 GND -> GND
 *   模块 TXD -> D3 (主控 RX)
 *   模块 RXD -> D4 (主控 TX)
 */
#include <Arduino.h>
#include <WTSerial.h>
#include <WT3000T.h>

#define SOFT_SERIAL_RX 3
#define SOFT_SERIAL_TX 4
#define MODULE_BAUD    115200   // 若模块为 9600，改成 9600

SoftwareSerialAdapter adapter(SOFT_SERIAL_RX, SOFT_SERIAL_TX);
WT3000T tts(adapter);

// 依次轮换 6 种发音人 / rotate through the six voices
const uint8_t VOICE_COUNT = 6;

String voiceTag(uint8_t idx) {
    switch (idx % VOICE_COUNT) {
        case 0:  return _STREAMER_AIJIA_;      // [m3]  艾佳 / 女声
        case 1:  return _STREAMER_AICHEN_;     // [m51] 艾诚 / 男声
        case 2:  return _STREAMER_AIDA_;       // [m52] 艾达 / 男声
        case 3:  return _STREAMER_AIQI_;       // [m53] 艾琪 / 女声
        case 4:  return _STREAMER_TANGLAOYA_;  // [m54] 唐老鸭 / 效果器
        default: return _STREAMER_AITONG_;     // [m55] 艾彤 / 女童声
    }
}

const char* voiceName(uint8_t idx) {
    static const char* names[VOICE_COUNT] = {
        "AIJIA", "AICHEN", "AIDA", "AIQI", "TANGLAOYA", "AITONG"
    };
    return names[idx % VOICE_COUNT];
}

void speakAll() {
    // 1) 设置音量（0~30） / volume 0-30
    tts.WT3000T_TTS_SetVolume(25);
    delay(100);

    // 2) 逐个发音人播报，语速 s5、音调 t5 / one phrase per voice, speed s5, pitch t5
    for (uint8_t i = 0; i < VOICE_COUNT; i++) {
        Serial.print("Speaking as: ");
        Serial.println(voiceName(i));

        tts.WT3000T_TTS_Trans(voiceTag(i) + _SPEED_5_ + _TONE_5_
                              + String("你好，我是发音人") + String(voiceName(i)));

        delay(4000);   // 等这一句播完 / wait for this phrase
    }

    // 3) 语速变化示例：s2 慢速 → s8 快速 / speed demo
    tts.WT3000T_TTS_Trans(_STREAMER_AIDA_ + _SPEED_2_ + String("这是较慢的语速"));
    delay(4000);
    tts.WT3000T_TTS_Trans(_STREAMER_AIDA_ + _SPEED_8_ + String("这是较快的语速"));
    delay(4000);

    // 4) 音调变化示例 / pitch demo
    tts.WT3000T_TTS_Trans(_STREAMER_AIDA_ + _TONE_2_ + String("音调较低"));
    delay(4000);
    tts.WT3000T_TTS_Trans(_STREAMER_AIDA_ + _TONE_8_ + String("音调较高"));
    delay(4000);

    // 5) Flash 文本：适合 AVR 等 RAM 紧张的主控 / keep long text in Flash
    tts.WT3000T_TTS_Trans(F("这一段文字存放在 Flash 中，可以显著降低内存占用"));
    delay(4000);
}

void setup() {
    Serial.begin(115200);
    Serial.println("WT3000T advanced demo");

    tts.begin(MODULE_BAUD);
    tts.WT3000T_TTS_SetCoder(WT3000T_TTS_UTF8);

    // 如需自定义帧格式（WT3000T 默认已是 2 字节长度 + 求和校验，一般无需修改）
    // tts.setFrameFormat(WT_SERIAL_LEN_2BYTE, WT_SERIAL_VERIFY_SUM);

    delay(500);
}

void loop() {
    speakAll();
    Serial.println("--- one round finished, restarting ---");
    delay(3000);
}
