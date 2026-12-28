/**
 * @file WTSerial.h
 * @author Zhou Gang (835825500@qq.com)
 * @brief WT Serial Communication Library - Hardware Abstraction and Reliable Communication Framework
 * @version 0.2
 * @date 2025-12-05
 * @copyright Copyright (c) 2025 Waytronic Technology Co., Ltd.
 *
 * Design Philosophy:
 * 1. Hardware Abstraction: Support any communication method through the SerialInterface interface
 * 2. Multiple Communication Modes: Send-only, blocking acknowledgment, and retransmission mechanism
 * 3. Clear API Design: Easy to understand and use
 * 4. Comprehensive Error Handling: Provide explicit return values and error messages
 */
#ifndef WTSerial_h
#define WTSerial_h

#include <stddef.h> // Include the definition of size_t
#include <stdint.h>

// ****************************************
// Type definitions - improve portability
// ****************************************
#ifdef __cplusplus
extern "C"
{
#endif

// Define types for non-Arduino environments
#ifndef ARDUINO
    typedef unsigned char uint8_t;
    typedef unsigned long uint32_t;
    typedef long long int64_t;
#endif

#ifdef __cplusplus
}
#endif

// ****************************************
// Public enum and constant definitions
// ****************************************

/**
 * @brief Number of bytes for the frame length field
 */
typedef enum
{
    WT_SERIAL_LEN_1BYTE = 1, // 1-byte length (0-255)
    WT_SERIAL_LEN_2BYTE = 2  // 2-byte length (0-65535)
} WTSerialLenByteLen;

/**
 * @brief Verification method
 */
typedef enum
{
    WT_SERIAL_VERIFY_SUM = 0, // Simple sum checksum
    WT_SERIAL_VERIFY_CRC32    // CRC32 checksum
} WTSerialVerify;

/**
 * @brief Communication flag bytes
 */
typedef enum
{
    WT_SERIAL_START_BYTE = 0x7E, // Frame start flag
    WT_SERIAL_END_BYTE = 0xEF    // Frame end flag
} WTSerialFlagByte;

/**
 * @brief Receive state machine states
 */
typedef enum
{
    WT_SERIAL_STATE_WAIT_START = 0, // Wait for start byte
    WT_SERIAL_STATE_READ_LEN,       // Read length field
    WT_SERIAL_STATE_READ_DATA,      // Read data field
    WT_SERIAL_STATE_VERIFY,         // Verify data
    WT_SERIAL_STATE_COMPLETE        // Frame reception complete
} WTSerialState;

// ****************************************
// Hardware abstraction interface - supports any communication method
// ****************************************

/**
 * @brief Serial communication interface
 * Users can implement this interface to support any communication method (hardware serial port, software serial port, other buses, etc.)
 */
class SerialInterface
{
  public:
    virtual ~SerialInterface() = default;

    /**
     * @brief Initialize the communication interface
     * @param baudRate Baud rate
     * @return true Initialization succeeded
     * @return false Initialization failed
     */
    virtual bool begin(long baudRate) = 0;

    /**
     * @brief Read one byte of data
     * @return int The byte read (0-255), -1 indicates no data
     */
    virtual int read() = 0;

    /**
     * @brief Write one byte of data
     * @param data Byte to write
     */
    virtual void write(uint8_t data) = 0;

    /**
     * @brief Write multiple bytes of data
     * @param data Data buffer pointer
     * @param len Data length
     */
    virtual void write(uint8_t* data, size_t len) = 0;

    /**
     * @brief Check if data is available for reading
     * @return true Data is available for reading
     * @return false No data available for reading
     */
    virtual bool available() = 0;

    /**
     * @brief Set read timeout
     * @param timeout Timeout (milliseconds)
     */
    virtual void setTimeout(unsigned long timeout) = 0;

    /**
     * @brief Get current timestamp (for timeout calculation)
     * @return unsigned long Current time (milliseconds)
     */
    virtual unsigned long millis() = 0;
};

// ****************************************
// Built-in adapter implementations - convenient for direct use
// ****************************************

#ifdef ARDUINO

// Include Arduino header only in Arduino environment
#include <Arduino.h>

/**
 * @brief Arduino hardware serial adapter
 */
class HardwareSerialAdapter : public SerialInterface
{
  public:
    /**
     * @brief Constructor
     * @param serial Arduino hardware serial instance (e.g., Serial, Serial1, etc.)
     */
    explicit HardwareSerialAdapter(HardwareSerial& serial) : serial_(serial) {}

    bool begin(long baudRate) override
    {
        serial_.begin(baudRate);
        return true;
    }

    int read() override { return serial_.read(); }

    void write(uint8_t data) override { serial_.write(data); }

    void write(uint8_t* data, size_t len) override { serial_.write(data, len); }

    bool available() override { return serial_.available(); }

    void setTimeout(unsigned long timeout) override { serial_.setTimeout(timeout); }

    unsigned long millis() override { return ::millis(); }

  private:
    HardwareSerial& serial_;
};

#if defined(__AVR__) || defined(ESP8266) || defined(ARDUINO_ARCH_ESP32)
#include <SoftwareSerial.h> // Include SoftwareSerial header

/**
 * @brief Arduino software serial adapter
 */
class SoftwareSerialAdapter : public SerialInterface
{
  public:
    /**
     * @brief Constructor
     * @param rxPin Receive pin
     * @param txPin Transmit pin
     */
    SoftwareSerialAdapter(uint16_t rxPin, uint16_t txPin) : serial_(rxPin, txPin) {}

    bool begin(long baudRate) override
    {
        serial_.begin(baudRate);
        return true;
    }

    int read() override { return serial_.read(); }

    void write(uint8_t data) override { serial_.write(data); }

    void write(uint8_t* data, size_t len) override { serial_.write(data, len); }

    bool available() override { return serial_.available(); }

    void setTimeout(unsigned long timeout) override { serial_.setTimeout(timeout); }

    unsigned long millis() override { return ::millis(); }

  private:
    SoftwareSerial serial_;
};
#endif

#endif // ARDUINO

// ****************************************
// Callback function type definition
// ****************************************

/**
 * @brief Acknowledgment verification callback function type
 * @param receivedData Complete received data packet
 * @param dataLen Length of received data packet
 * @return true Acknowledgment matches expectation
 * @return false Acknowledgment does not match expectation
 */
typedef bool (*AckVerifyCallback)(uint8_t* receivedData, uint16_t dataLen);

// ****************************************
// Core communication class - implements reliable communication functions
// ****************************************

/**
 * @brief WT serial communication core class
 * Provides three communication modes: send-only, blocking wait for acknowledgment, and retransmission mechanism
 */
class WTSerial
{
  public:
    /**
     * @brief Constructor
     * @param serial SerialInterface instance for actual communication operations
     */
    explicit WTSerial(SerialInterface& serial);

    /**
     * @brief Initialize communication
     * @param baudRate Baud rate
     * @return true Initialization succeeded
     * @return false Initialization failed
     */
    bool begin(long baudRate);

    /**
     * @brief Set frame format
     * @param lenByteLen Number of bytes in the length field
     * @param verify Verification method
     */
    void setFrameFormat(WTSerialLenByteLen lenByteLen, WTSerialVerify verify);

    // ****************************************
    // Communication Mode 1: Send-only
    // ****************************************

    /**
     * @brief Send data (send-only, no acknowledgment)
     * @param data Data buffer to send
     * @param len Data length
     */
    void send(uint8_t* data, uint16_t len);

    // ****************************************
    // Communication Mode 2: Blocking wait for acknowledgment
    // ****************************************

    /**
     * @brief Send data and block waiting for acknowledgment
     * @param data Data buffer to send
     * @param len Data length
     * @param expectedAck Expected acknowledgment packet
     * @param ackLen Acknowledgment packet length
     * @param timeout Timeout (milliseconds), default 1000ms
     * @return true Transmission succeeded and correct acknowledgment received
     * @return false Transmission failed, timed out, or incorrect acknowledgment received
     */
    bool sendWithAck(uint8_t* data,
                     uint16_t len,
                     uint8_t* expectedAck,
                     uint16_t ackLen,
                     unsigned long timeout = 1000);

    // ****************************************
    // Communication Mode 2: Blocking wait for acknowledgment (callback version)
    // ****************************************

    /**
     * @brief Send data and block waiting for acknowledgment (verified via callback)
     * @param data Data buffer to send
     * @param len Data length
     * @param ackVerify Acknowledgment verification callback function
     * @param timeout Timeout (milliseconds), default 1000ms
     * @return true Transmission succeeded and correct acknowledgment received
     * @return false Transmission failed, timed out, or incorrect acknowledgment received
     */
    bool sendWithAck(uint8_t* data,
                     uint16_t len,
                     AckVerifyCallback ackVerify,
                     unsigned long timeout = 1000);

    // ****************************************
    // Communication Mode 3: Reliable communication with retransmission mechanism
    // ****************************************

    /**
     * @brief Send data with retransmission mechanism
     * @param data Data buffer to send
     * @param len Data length
     * @param expectedAck Expected acknowledgment packet
     * @param ackLen Acknowledgment packet length
     * @param maxRetries Maximum retry count, default 3
     * @param retryInterval Retry interval (milliseconds), default 500ms
     * @param timeout Timeout for each acknowledgment wait (milliseconds), default 1000ms
     * @return true Transmission succeeded and correct acknowledgment received
     * @return false Still failed after reaching maximum retries
     */
    bool sendWithRetry(uint8_t* data,
                       uint16_t len,
                       uint8_t* expectedAck,
                       uint16_t ackLen,
                       int maxRetries = 3,
                       unsigned long retryInterval = 500,
                       unsigned long timeout = 1000);

    // ****************************************
    // Communication Mode 3: Reliable communication with retransmission mechanism (callback version)
    // ****************************************

    /**
     * @brief Send data with retransmission mechanism (verified via callback)
     * @param data Data buffer to send
     * @param len Data length
     * @param ackVerify Acknowledgment verification callback function
     * @param maxRetries Maximum retry count, default 3
     * @param retryInterval Retry interval (milliseconds), default 500ms
     * @param timeout Timeout for each acknowledgment wait (milliseconds), default 1000ms
     * @return true Transmission succeeded and correct acknowledgment received
     * @return false Still failed after reaching maximum retries
     */
    bool sendWithRetry(uint8_t* data,
                       uint16_t len,
                       AckVerifyCallback ackVerify,
                       int maxRetries = 3,
                       unsigned long retryInterval = 500,
                       unsigned long timeout = 1000);

    // ****************************************
    // Receive function
    // ****************************************

    /**
     * @brief Receive data
     * @param buffer Receive buffer
     * @param bufferSize Buffer size
     * @param actualLen Actual received data length (output parameter)
     * @return true Complete frame received
     * @return false Complete frame not received or buffer overflow
     */
    bool receive(uint8_t* buffer, uint16_t bufferSize, uint16_t& actualLen);

    // ****************************************
    // Streaming sender function
    // ****************************************

    /**
     * @brief Streaming sender - supports chunked transmission, large data, and Flash strings
     *
     * Usage:
     *   auto streamer = serial.stream(dataLen);  // Create streaming sender
     *   streamer.write(header, headerLen);       // Send arbitrary data chunk
     *   streamer.write_P(flashData, dataLen);    // Send from Flash
     *   streamer.end();                          // End and automatically send checksum and end byte
     */
    class WTSerialStreamer
    {
      public:
        /**
         * @brief Destructor - automatically calls end() to complete transmission
         */
        ~WTSerialStreamer() { end(); }

        /**
         * @brief Send a single byte (RAM)
         * @param data Byte to send
         */
        void write(uint8_t data);

        /**
         * @brief Send multiple bytes (RAM)
         * @param data Data buffer pointer
         * @param len Data length
         */
        void write(const uint8_t* data, size_t len);

        /**
         * @brief Send multiple bytes (Flash/PROGMEM)
         * @param data Data pointer in Flash
         * @param len Data length
         */
        void write_P(const char* data, size_t len);

        /**
         * @brief End transmission - automatically calculates checksum, sends checksum and end byte
         */
        void end();

        /**
         * @brief Abort transmission - does not send checksum or end byte
         */
        void abort();

      private:
        friend class WTSerial;
        WTSerialStreamer(WTSerial& serial, uint16_t dataLen);
        WTSerialStreamer(const WTSerialStreamer&)            = delete;
        WTSerialStreamer& operator=(const WTSerialStreamer&) = delete;
        WTSerialStreamer(WTSerialStreamer&&)                 = delete;
        WTSerialStreamer& operator=(WTSerialStreamer&&)      = delete;

        WTSerial& serial_;
        uint8_t checksum_;
        bool ended_;
        bool aborted_;
    };

    /**
     * @brief Create streaming sender
     * @param dataLen Data field length (excluding start byte, length field, checksum, and end byte)
     * @return WTSerialStreamer* Streaming sender pointer (must manually call delete or use unique_ptr)
     */
    WTSerialStreamer* stream(uint16_t dataLen);

  private:
    /**
     * @brief Calculate checksum
     * @param data Data buffer
     * @param len Data length
     * @return uint8_t Checksum
     */
    uint8_t calculateChecksum(uint8_t* data, uint16_t len);

    /**
     * @brief Send a complete frame (including start byte, length, data, checksum, end byte)
     * @param data Data buffer
     * @param len Data length
     */
    void sendFrame(uint8_t* data, uint16_t len);

  public:
    /**
     * @brief Set receive timeout
     * @param timeout Timeout (milliseconds)
     */
    void setReceiveTimeout(unsigned long timeout);

    /**
     * @brief Expose raw serial write capability (for subclasses to bypass base class frame encapsulation)
     *
     * Mainly used to implement protocols with non-WTSerial standard frame formats (such as plain-text AT commands),
     * subclasses can directly write raw byte streams without 0x7E/length/checksum/0xEF frame encapsulation.
     */
    void rawWrite(uint8_t data);
    void rawWrite(const uint8_t* data, size_t len);

    /**
     * @brief Expose raw serial read capability (for subclasses to read back without frame parsing)
     */
    int rawRead();

    /**
     * @brief Check if serial port has readable data
     */
    bool rawAvailable();

    /**
     * @brief Get current timestamp (milliseconds)
     */
    unsigned long rawMillis();

    /**
     * @brief Get length field byte count configuration
     * @return WTSerialLenByteLen Number of bytes in the length field
     */
    WTSerialLenByteLen getLenByteLen() const { return lenByteLen_; }

    /**
     * @brief Get verification method configuration
     * @return WTSerialVerify Verification method
     */
    WTSerialVerify getVerify() const { return verify_; }

  private:
    SerialInterface& serial_;       // Communication interface instance
    WTSerialLenByteLen lenByteLen_; // Number of bytes in the length field
    WTSerialVerify verify_;         // Verification method
    WTSerialState state_;           // Receive state machine state
    uint16_t dataLen_;              // Current received data length
    uint16_t frameLen_;             // Expected current frame length (used by receive state machine)
    uint8_t lenHigh_;               // Temporary storage for high byte of 2-byte length field
    uint32_t checksum_;             // Checksum value
    unsigned long lastReceiveTime_; // Timestamp of last received byte
    unsigned long receiveTimeout_;  // Receive timeout (milliseconds)
};

#endif
