/**
 * @file WT3000T_Advanced.ino
 * @brief WT3000T-M01 advanced demo: voice, speech rate, pitch, volume, and Flash strings
 *
 * Wiring:
 *   Module VCC -> 5V
 *   Module GND -> GND
 *   Module TXD -> D3 (MCU RX)
 *   Module RXD -> D4 (MCU TX)
 */
#include <Arduino.h>
#include <WTSerial.h>
#include <WT3000T.h>

#define SOFT_SERIAL_RX 3
#define SOFT_SERIAL_TX 4
#define MODULE_BAUD    115200   // Change to 9600 if the module baud rate is 9600

SoftwareSerialAdapter adapter(SOFT_SERIAL_RX, SOFT_SERIAL_TX);
WT3000T tts(adapter);

// Rotate through the 6 voices
const uint8_t VOICE_COUNT = 6;

String voiceTag(uint8_t idx) {
    switch (idx % VOICE_COUNT) {
        case 0:  return _STREAMER_AIJIA_;      // [m3]  Aijia / Female
        case 1:  return _STREAMER_AICHEN_;     // [m51] Aicheng / Male
        case 2:  return _STREAMER_AIDA_;       // [m52] Aida / Male
        case 3:  return _STREAMER_AIQI_;       // [m53] Aiqi / Female
        case 4:  return _STREAMER_TANGLAOYA_;  // [m54] Tanglaoya / Sound Effect
        default: return _STREAMER_AITONG_;     // [m55] Aitong / Female Child
    }
}

const char* voiceName(uint8_t idx) {
    static const char* names[VOICE_COUNT] = {
        "AIJIA", "AICHEN", "AIDA", "AIQI", "TANGLAOYA", "AITONG"
    };
    return names[idx % VOICE_COUNT];
}

void speakAll() {
    // 1) Set volume (0-30)
    tts.WT3000T_TTS_SetVolume(25);
    delay(100);

    // 2) Speak with each voice in turn, speech rate s5, pitch t5
    for (uint8_t i = 0; i < VOICE_COUNT; i++) {
        Serial.print("Speaking as: ");
        Serial.println(voiceName(i));

        tts.WT3000T_TTS_Trans(voiceTag(i) + _SPEED_5_ + _TONE_5_
                              + String("Hello, I am speaker ") + String(voiceName(i)));

        delay(4000);   // Wait for this phrase to finish
    }

    // 3) Speech rate demo: s2 slow -> s8 fast
    tts.WT3000T_TTS_Trans(_STREAMER_AIDA_ + _SPEED_2_ + String("This is a slower speech rate"));
    delay(4000);
    tts.WT3000T_TTS_Trans(_STREAMER_AIDA_ + _SPEED_8_ + String("This is a faster speech rate"));
    delay(4000);

    // 4) Pitch demo
    tts.WT3000T_TTS_Trans(_STREAMER_AIDA_ + _TONE_2_ + String("Lower pitch"));
    delay(4000);
    tts.WT3000T_TTS_Trans(_STREAMER_AIDA_ + _TONE_8_ + String("Higher pitch"));
    delay(4000);

    // 5) Flash string: suitable for RAM-constrained MCUs such as AVR
    tts.WT3000T_TTS_Trans(F("This text is stored in Flash, which significantly reduces RAM usage"));
    delay(4000);
}

void setup() {
    Serial.begin(115200);
    Serial.println("WT3000T advanced demo");

    tts.begin(MODULE_BAUD);
    tts.WT3000T_TTS_SetCoder(WT3000T_TTS_UTF8);

    // To customize the frame format (WT3000T defaults to 2-byte length + checksum verification, usually no change needed)
    // tts.setFrameFormat(WT_SERIAL_LEN_2BYTE, WT_SERIAL_VERIFY_SUM);

    delay(500);
}

void loop() {
    speakAll();
    Serial.println("--- one round finished, restarting ---");
    delay(3000);
}
