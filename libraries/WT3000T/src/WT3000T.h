/**
 * @file WT3000T.h
 * @author Zhou Gang
 * @brief WT3000T TTS support
 * @version 0.1
 * @date 2025-12-03
 * @copyright Copyright (c) 2025 Waytronic
 */
#ifndef _WT3000T_h
#define _WT3000T_h

#ifdef ARDUINO
#include <Arduino.h> // Required in Arduino environment for the String class and Flash string support
#endif

#include "WTSerial.h"

typedef enum
{
    WT3000T_TTS_UTF8 = 6,
    WT3000T_TTS_GBK = 2,
    WT3000T_TTS_ASCCI = 1,
} WT3000T_CODER;

#define _STREAMER_AIJIA_     String("[m3]")  // Aijia (Female)
#define _STREAMER_AICHEN_    String("[m51]") // Aicheng (Male)
#define _STREAMER_AIDA_      String("[m52]") // Aida (Male)
#define _STREAMER_AIQI_      String("[m53]") // Aiqi (Female)
#define _STREAMER_TANGLAOYA_ String("[m54]") // Tanglaoya (Sound Effect)
#define _STREAMER_AITONG_    String("[m55]") // Aitong (Female Child)

#define _SPEED_0_  String("[s0]")
#define _SPEED_1_  String("[s1]")
#define _SPEED_2_  String("[s2]")
#define _SPEED_3_  String("[s3]")
#define _SPEED_4_  String("[s4]")
#define _SPEED_5_  String("[s5]")
#define _SPEED_6_  String("[s6]")
#define _SPEED_7_  String("[s7]")
#define _SPEED_8_  String("[s8]")
#define _SPEED_9_  String("[s9]")
#define _SPEED_10_ String("[s10]")

#define _TONE_0_  String("[t0]")
#define _TONE_1_  String("[t1]")
#define _TONE_2_  String("[t2]")
#define _TONE_3_  String("[t3]")
#define _TONE_4_  String("[t4]")
#define _TONE_5_  String("[t5]")
#define _TONE_6_  String("[t6]")
#define _TONE_7_  String("[t7]")
#define _TONE_8_  String("[t8]")
#define _TONE_9_  String("[t9]")
#define _TONE_10_ String("[t10]")

/**
 * @brief WT3000T Voice Synthesis Module class
 * Refactored version: supports only the SerialInterface interface; direct pin parameters are no longer supported.
 */
class WT3000T : public WTSerial
{
  public:
    /**
     * @brief Constructor - uses a custom SerialInterface
     * @param serial SerialInterface instance
     */
    explicit WT3000T(SerialInterface& serial) : WTSerial(serial), coder_(WT3000T_TTS_UTF8)
    {
        setFrameFormat(WT_SERIAL_LEN_2BYTE, WT_SERIAL_VERIFY_SUM);
    }

    /**
     * @brief Send TTS text for speech synthesis (RAM string version)
     * @param ttsData Text data to synthesize, max 2000 bytes (approx. 1000 Chinese characters)
     */
    void WT3000T_TTS_Trans(String ttsData);

    /**
     * @brief Send TTS text for speech synthesis (Flash string version)
     * @param ttsDataFlash Text data in Flash to save RAM
     */
    void WT3000T_TTS_Trans(const __FlashStringHelper* ttsDataFlash);

    /**
     * @brief Set encoding format
     * @param coder Encoding format (WT3000T_CODER)
     */
    void WT3000T_TTS_SetCoder(WT3000T_CODER coder);

    /**
     * @brief Set volume
     * @param vol Volume value, range 0-30
     */
    void WT3000T_TTS_SetVolume(uint8_t vol);

  private:
    WT3000T_CODER coder_; // Encoding format
    void WT3000T_Send(uint8_t* data, uint16_t len);
    void WT3000T_SendTtsData(const char* data, size_t dataLen, bool isFlash);
};

#endif
