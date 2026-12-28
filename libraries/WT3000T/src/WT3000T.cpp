/**
 * @file WT3000T.cpp
 * @author Zhou Gang (835825500@qq.com)
 * @brief WT3000T TTS support methods
 * @version 0.2
 * @date 2025-12-05
 * @copyright Copyright (c) 2025 Waytronic Technology Co., Ltd.
 */

/******************************************************
 * @brief WT3000T TTS support interface
 * WT3000T_TTS_Trans: send TTS text
 * WT3000T_TTS_SetCoder: set encoding format
 * WT3000T_TTS_SetVolume: set volume
 ******************************************************/
#include "WT3000T.h"

#ifdef ARDUINO
#include <Arduino.h>
#endif

// Implement member functions of the WT3000T class

void WT3000T::WT3000T_TTS_Trans(String ttsData)
{
    size_t dataLen = ttsData.length();
    if (dataLen == 0) { return; }
    WT3000T_SendTtsData(ttsData.c_str(), dataLen, false);
}

#ifdef ARDUINO
void WT3000T::WT3000T_TTS_Trans(const __FlashStringHelper* ttsDataFlash)
{
    size_t dataLen = strlen_P(reinterpret_cast<const char*>(ttsDataFlash));
    if (dataLen == 0) { return; }
    WT3000T_SendTtsData(reinterpret_cast<const char*>(ttsDataFlash), dataLen, true);
}
#endif

void WT3000T::WT3000T_SendTtsData(const char* data, size_t dataLen, bool isFlash)
{
    // Calculate packet count (up to 255 bytes of data per packet)
    uint16_t packetCount = (dataLen + 254) / 255;

    // Calculate total frame data field length
    // Data field = 3 (module packet header) + (3 (per-packet overhead: 0x03 0xE8 length) + data) * packet count
    //            = dataLen + 3 * packetCount + 3
    uint16_t frameDataLen = dataLen + 3 * packetCount + 3;

    // Use streaming sender
    WTSerial::WTSerialStreamer* streamer = stream(frameDataLen);
    if (streamer == nullptr) { return; }

    // Send module packet header 0x01, 0x00, 0x03
    uint8_t moduleHeader[] = {0x01, 0x00, 0x03};
    streamer->write(moduleHeader, sizeof(moduleHeader));

    // Send TTS data in packets
    const char* flashPtr = data;
    const char* ramPtr = data;
    size_t remaining = dataLen;

    while (remaining > 0)
    {
        uint8_t chunkSize = (remaining > 255) ? 255 : remaining;

        // Send TTS packet header: 0x03 0xE8 data length
        uint8_t ttsHeader[] = {0x03, 0xE8, chunkSize};
        streamer->write(ttsHeader, sizeof(ttsHeader));

        // Send data
        if (isFlash)
        {
            streamer->write_P(flashPtr, chunkSize);
            flashPtr += chunkSize;
        }
        else
        {
            streamer->write(reinterpret_cast<const uint8_t*>(ramPtr), chunkSize);
            ramPtr += chunkSize;
        }

        remaining -= chunkSize;
    }

    // Automatically calculate checksum, send checksum and end byte
    streamer->end();
    delete streamer;

    delay(20);
}

void WT3000T::WT3000T_TTS_SetCoder(WT3000T_CODER coder)
{
    uint8_t sendData[7] = {0x03, 0xEF, 0x01, 0x06};
    sendData[3]         = coder;
    WT3000T_Send(sendData, sizeof(sendData));
    delay(20);
}

void WT3000T::WT3000T_TTS_SetVolume(uint8_t vol)
{
    uint8_t sendData[4] = {0x00, 0xCC, 0x01, 0x01};
    sendData[3]         = vol;
    WT3000T_Send(sendData, sizeof(sendData));
    delay(20);
}

void WT3000T::WT3000T_Send(uint8_t* data, uint16_t len)
{
    const uint8_t PACKET_HEADER[]   = {0x01, 0x00, 0x03}; // Sequence number + acknowledgment flag + data frame source
    const size_t PACKET_HEADER_SIZE = sizeof(PACKET_HEADER);

    // Use streaming sender
    WTSerial::WTSerialStreamer* streamer = stream(len + PACKET_HEADER_SIZE);
    if (streamer == nullptr) { return; }

    streamer->write(PACKET_HEADER, PACKET_HEADER_SIZE);
    streamer->write(data, len);
    streamer->end();
    delete streamer;

    delay(20);
}
