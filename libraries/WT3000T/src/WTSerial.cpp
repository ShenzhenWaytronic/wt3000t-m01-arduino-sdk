/**
 * @file WTSerial.cpp
 * @author Zhou Gang (835825500@qq.com)
 * @brief WT Serial Communication Library implementation
 * @version 0.2
 * @date 2025-12-05
 * @copyright Copyright (c) 2025 Waytronic Technology Co., Ltd.
 */
#include "WTSerial.h"

#ifndef ARDUINO
#include <string.h>
#endif

// ****************************************
// Constructor and initialization
// ****************************************

WTSerial::WTSerial(SerialInterface& serial)
    : serial_(serial),
      lenByteLen_(WT_SERIAL_LEN_1BYTE),
      verify_(WT_SERIAL_VERIFY_SUM),
      state_(WT_SERIAL_STATE_WAIT_START),
      dataLen_(0),
      frameLen_(0),
      lenHigh_(0),
      checksum_(0),
      lastReceiveTime_(0),
      receiveTimeout_(100) {  // Default receive timeout: 100ms
}

// Set receive timeout
void WTSerial::setReceiveTimeout(unsigned long timeout) {
    receiveTimeout_ = timeout;
}

void WTSerial::rawWrite(uint8_t data) {
    serial_.write(data);
}

void WTSerial::rawWrite(const uint8_t* data, size_t len) {
    serial_.write(const_cast<uint8_t*>(data), len);
}

int WTSerial::rawRead() {
    return serial_.read();
}

bool WTSerial::rawAvailable() {
    return serial_.available();
}

unsigned long WTSerial::rawMillis() {
    return serial_.millis();
}

bool WTSerial::begin(long baudRate) {
    return serial_.begin(baudRate);
}

void WTSerial::setFrameFormat(WTSerialLenByteLen lenByteLen, WTSerialVerify verify) {
    lenByteLen_ = lenByteLen;
    verify_ = verify;
}

uint8_t WTSerial::calculateChecksum(uint8_t* data, uint16_t len) {
    uint8_t sum = 0;
    for (uint16_t i = 0; i < len; i++) {
        sum += data[i];
    }
    return sum;
}

// ****************************************
// Private helper functions
// ****************************************


// ****************************************
// Communication Mode 2: Blocking wait for acknowledgment (callback version)
// ****************************************

bool WTSerial::sendWithAck(uint8_t* data, uint16_t len,
                          AckVerifyCallback ackVerify,
                          unsigned long timeout) {
    // Clear receive buffer
    while (serial_.available()) {
        serial_.read();
    }

    // Send data
    sendFrame(data, len);

    // Set timeout
    unsigned long startTime = serial_.millis();

    // Wait for acknowledgment
    uint8_t receivedBuffer[256];
    uint16_t receivedLen = 0;

    while (serial_.millis() - startTime < timeout) {
        if (serial_.available()) {
            int byte = serial_.read();
            if (byte != -1) {
                if (receivedLen < 255) { // Leave one byte of safety margin
                    receivedBuffer[receivedLen++] = (uint8_t)byte;

                    // Verify received data using callback
                    if (ackVerify(receivedBuffer, receivedLen)) {
                        // Acknowledgment matches expected
                        return true;
                    }
                } else {
                    // Buffer about to overflow, reset
                    receivedLen = 0;
                }
            }
        }
    }

    // Timeout
    return false;
}

// ****************************************
// Communication Mode 3: Reliable communication with retransmission mechanism (callback version)
// ****************************************

bool WTSerial::sendWithRetry(uint8_t* data, uint16_t len,
                           AckVerifyCallback ackVerify,
                           int maxRetries, unsigned long retryInterval,
                           unsigned long timeout) {
    for (int retry = 0; retry <= maxRetries; retry++) {
        // Attempt to send and wait for acknowledgment
        if (sendWithAck(data, len, ackVerify, timeout)) {
            return true;
        }

        // If not the last retry, wait for retry interval
        if (retry < maxRetries) {
            unsigned long startTime = serial_.millis();
            while (serial_.millis() - startTime < retryInterval) {
                // Wait
            }
        }
    }

    // All retries failed
    return false;
}

void WTSerial::sendFrame(uint8_t* data, uint16_t len)
{
    uint8_t sum = 0;

    // Send start byte
    serial_.write(WT_SERIAL_START_BYTE);

    // Send length field
    if (lenByteLen_ == WT_SERIAL_LEN_1BYTE)
    {
        uint8_t frameLen = (len + 2) & 0xFF; // Data length + checksum + end byte
        serial_.write(frameLen);

        if (verify_ == WT_SERIAL_VERIFY_SUM)
        {
            sum += frameLen;
        }
    }
    else if (lenByteLen_ == WT_SERIAL_LEN_2BYTE)
    {
        uint16_t frameLen = (len + 3) & 0xFFFF; // Data length + checksum + end byte + length high byte
        serial_.write((frameLen >> 8) & 0xFF);
        serial_.write(frameLen & 0xFF);

        if (verify_ == WT_SERIAL_VERIFY_SUM)
        {
            sum += (frameLen >> 8) & 0xFF;
            sum += frameLen & 0xFF;
        }
    }

    // Send data
    serial_.write(data, len);

    // Calculate and send checksum
    if (verify_ == WT_SERIAL_VERIFY_SUM)
    {
        sum += calculateChecksum(data, len);
        serial_.write(sum);
    }
    else if (verify_ == WT_SERIAL_VERIFY_CRC32)
    {
        // TODO: Implement CRC32 verification
        // Checksum not sent for now
    }

    // Send end byte
    serial_.write(WT_SERIAL_END_BYTE);
}

// ****************************************
// Communication Mode 1: Send-only
// ****************************************

void WTSerial::send(uint8_t* data, uint16_t len) { sendFrame(data, len); }

// ****************************************
// Communication Mode 2: Blocking wait for acknowledgment
// ****************************************

bool WTSerial::sendWithAck(uint8_t* data,
                           uint16_t len,
                           uint8_t* expectedAck,
                           uint16_t ackLen,
                           unsigned long timeout)
{
    // Clear receive buffer
    while (serial_.available())
    {
        serial_.read();
    }

    // Send data
    sendFrame(data, len);

    // Set timeout
    unsigned long startTime = serial_.millis();

    // Wait for acknowledgment
    uint16_t receivedLen = 0;
    uint8_t receivedBuffer[256];

    while (serial_.millis() - startTime < timeout)
    {
        if (serial_.available())
        {
            int byte = serial_.read();
            if (byte != -1)
            {
                if (receivedLen < 256)
                {
                    receivedBuffer[receivedLen++] = (uint8_t)byte;

                    // Check if enough data has been received
                    if (receivedLen == ackLen)
                    {
                        // Compare received data with expected acknowledgment
                        bool match = true;
                        for (uint16_t i = 0; i < ackLen; i++)
                        {
                            if (receivedBuffer[i] != expectedAck[i])
                            {
                                match = false;
                                break;
                            }
                        }

                        if (match)
                        {
                            // Correct acknowledgment received
                            return true;
                        }

                        // Not the expected acknowledgment, continue receiving
                        receivedLen = 0;
                    }
                }
                else
                {
                    // Buffer overflow, reset
                    receivedLen = 0;
                }
            }
        }
    }

    // Timeout
    return false;
}

// ****************************************
// Communication Mode 3: Reliable communication with retransmission mechanism
// ****************************************

bool WTSerial::sendWithRetry(uint8_t* data,
                             uint16_t len,
                             uint8_t* expectedAck,
                             uint16_t ackLen,
                             int maxRetries,
                             unsigned long retryInterval,
                             unsigned long timeout)
{
    for (int retry = 0; retry <= maxRetries; retry++)
    {
        // Attempt to send and wait for acknowledgment
        if (sendWithAck(data, len, expectedAck, ackLen, timeout))
        {
            return true;
        }

        // If not the last retry, wait for retry interval
        if (retry < maxRetries)
        {
            unsigned long startTime = serial_.millis();
            while (serial_.millis() - startTime < retryInterval)
            {
                // Wait
            }
        }
    }

    // All retries failed
    return false;
}

// ****************************************
// Receive function
// ****************************************

bool WTSerial::receive(uint8_t* buffer, uint16_t bufferSize, uint16_t& actualLen)
{
    while (serial_.available())
    {
        // Check receive timeout: if not waiting for start byte and no new byte received within timeout
        if (state_ != WT_SERIAL_STATE_WAIT_START) {
            unsigned long currentTime = serial_.millis();
            if (currentTime - lastReceiveTime_ > receiveTimeout_) {
                // Timeout, reset state machine to initial state
                dataLen_ = 0;
                checksum_ = 0;
                frameLen_ = 0;
                state_ = WT_SERIAL_STATE_WAIT_START;
            }
        }

        int byte = serial_.read();
        if (byte == -1)
        {
            continue;
        }

        uint8_t currentByte = (uint8_t)byte;

        // Update timestamp of last received byte
        lastReceiveTime_ = serial_.millis();

        switch (state_)
        {
            case WT_SERIAL_STATE_WAIT_START:
                if (currentByte == WT_SERIAL_START_BYTE)
                {
                    dataLen_ = 0;
                    checksum_ = 0;
                    frameLen_ = 0;
                    state_ = WT_SERIAL_STATE_READ_LEN;
                }
                break;

            case WT_SERIAL_STATE_READ_LEN:
                if (lenByteLen_ == WT_SERIAL_LEN_1BYTE)
                {
                    frameLen_ = currentByte;
                    if (verify_ == WT_SERIAL_VERIFY_SUM)
                    {
                        checksum_ += currentByte;
                    }
                    state_ = WT_SERIAL_STATE_READ_DATA;
                }
                else if (lenByteLen_ == WT_SERIAL_LEN_2BYTE)
                {
                    if (dataLen_ == 0)
                    {
                        lenHigh_ = currentByte;
                        dataLen_ = 1;
                    }
                    else
                    {
                        frameLen_ = (lenHigh_ << 8) | currentByte;
                        if (verify_ == WT_SERIAL_VERIFY_SUM)
                        {
                            checksum_ += lenHigh_;
                            checksum_ += currentByte;
                        }
                        dataLen_ = 0;
                        state_ = WT_SERIAL_STATE_READ_DATA;
                    }
                }
                break;

            case WT_SERIAL_STATE_READ_DATA:
                if (dataLen_ < bufferSize - 1)
                { // Reserve one byte for checksum
                    buffer[dataLen_] = currentByte;

                    if (verify_ == WT_SERIAL_VERIFY_SUM)
                    {
                        checksum_ += currentByte;
                    }

                    dataLen_++;

                    // Check if all data has been read
                    if (lenByteLen_ == WT_SERIAL_LEN_1BYTE)
                    {
                        // LEN_1BYTE: frameLen = data length + checksum + end byte
                        if (dataLen_ >= (frameLen_ - 2))
                        {
                            state_ = WT_SERIAL_STATE_VERIFY;
                        }
                    }
                    else if (lenByteLen_ == WT_SERIAL_LEN_2BYTE)
                    {
                        // LEN_2BYTE: frameLen = data length + checksum + end byte + length high byte
                        if (dataLen_ >= (frameLen_ - 3))
                        {
                            state_ = WT_SERIAL_STATE_VERIFY;
                        }
                    }
                }
                else
                {
                    // Buffer overflow, reset state machine
                    state_ = WT_SERIAL_STATE_WAIT_START;
                }
                break;

            case WT_SERIAL_STATE_VERIFY:
                if (verify_ == WT_SERIAL_VERIFY_SUM)
                {
                    if ((uint8_t)checksum_ == currentByte)
                    {
                        // Checksum passed, wait for end byte
                        state_ = WT_SERIAL_STATE_COMPLETE;
                    }
                    else
                    {
                        // Checksum failed
                        state_ = WT_SERIAL_STATE_WAIT_START;
                    }
                }
                else if (verify_ == WT_SERIAL_VERIFY_CRC32)
                {
                    // TODO: Implement CRC32 verification
                    // Skip for now
                    state_ = WT_SERIAL_STATE_COMPLETE;
                }
                break;

            case WT_SERIAL_STATE_COMPLETE:
                if (currentByte == WT_SERIAL_END_BYTE)
                {
                    // Complete frame received
                    actualLen = dataLen_;
                    state_ = WT_SERIAL_STATE_WAIT_START;
                    return true;
                }
                // Invalid end byte, reset
                state_ = WT_SERIAL_STATE_WAIT_START;
                break;
        }
    }

    // Complete frame not received
    actualLen = 0;
    return false;
}

// ****************************************
// Streaming sender function
// ****************************************

WTSerial::WTSerialStreamer::WTSerialStreamer(WTSerial& serial, uint16_t dataLen)
    : serial_(serial), checksum_(0), ended_(false), aborted_(false)
{
    SerialInterface& s = serial_.serial_;

    // Send start byte and length field
    s.write(WT_SERIAL_START_BYTE);

    if (serial_.getLenByteLen() == WT_SERIAL_LEN_1BYTE)
    {
        uint8_t frameLen = (dataLen + 2) & 0xFF; // Data length + checksum + end byte
        s.write(frameLen);
        if (serial_.getVerify() == WT_SERIAL_VERIFY_SUM)
        {
            checksum_ += frameLen;
        }
    }
    else if (serial_.getLenByteLen() == WT_SERIAL_LEN_2BYTE)
    {
        uint16_t frameLen = (dataLen + 3) & 0xFFFF; // Data length + checksum + end byte + length high byte
        s.write((frameLen >> 8) & 0xFF);
        s.write(frameLen & 0xFF);
        if (serial_.getVerify() == WT_SERIAL_VERIFY_SUM)
        {
            checksum_ += (frameLen >> 8) & 0xFF;
            checksum_ += frameLen & 0xFF;
        }
    }
}

void WTSerial::WTSerialStreamer::write(uint8_t data)
{
    if (ended_ || aborted_) { return; }
    serial_.serial_.write(data);
    if (serial_.getVerify() == WT_SERIAL_VERIFY_SUM)
    {
        checksum_ += data;
    }
}

void WTSerial::WTSerialStreamer::write(const uint8_t* data, size_t len)
{
    if (ended_ || aborted_) { return; }
    serial_.serial_.write(const_cast<uint8_t*>(data), len);
    if (serial_.getVerify() == WT_SERIAL_VERIFY_SUM)
    {
        for (size_t i = 0; i < len; i++)
        {
            checksum_ += data[i];
        }
    }
}

void WTSerial::WTSerialStreamer::write_P(const char* data, size_t len)
{
    if (ended_ || aborted_) { return; }

    // Send Flash data in chunks using a stack buffer
    uint8_t buffer[32];
    size_t remaining = len;

    while (remaining > 0)
    {
        size_t chunkSize = (remaining < sizeof(buffer)) ? remaining : sizeof(buffer);
    #ifdef ARDUINO
        memcpy_P(buffer, data, chunkSize);
    #else
        memcpy(buffer, data, chunkSize);
    #endif
        serial_.serial_.write(buffer, chunkSize);

        if (serial_.getVerify() == WT_SERIAL_VERIFY_SUM)
        {
            for (size_t i = 0; i < chunkSize; i++)
            {
                checksum_ += buffer[i];
            }
        }

        data += chunkSize;
        remaining -= chunkSize;
    }
}

void WTSerial::WTSerialStreamer::end()
{
    if (ended_ || aborted_) { return; }
    ended_ = true;

    // Send checksum
    if (serial_.getVerify() == WT_SERIAL_VERIFY_SUM)
    {
        serial_.serial_.write(checksum_);
    }
    else if (serial_.getVerify() == WT_SERIAL_VERIFY_CRC32)
    {
        // TODO: Implement CRC32 verification
    }

    // Send end byte
    serial_.serial_.write(WT_SERIAL_END_BYTE);
}

void WTSerial::WTSerialStreamer::abort()
{
    if (ended_) { return; }
    aborted_ = true;
}

WTSerial::WTSerialStreamer* WTSerial::stream(uint16_t dataLen)
{
    return new WTSerialStreamer(*this, dataLen);
}
