#ifndef SoftwareSerial_h
#define SoftwareSerial_h

#include<Arduino.h>

#include <inttypes.h>
#include <Stream.h>

#define DEFAULT_BAUD_RATE 115200

class SoftwareSerial : public Stream
{
public:
    SoftwareSerial(int receivePin, int transmitPin, bool inverse_logic = false, unsigned int buffSize = 64);
    ~SoftwareSerial();
    void begin(uint32_t speed);
    long baudRate();
    void setTransmitEnablePin(int transmitEnablePin);

    bool overflow();
    int peek();

    virtual size_t write(uint8_t byte);
    virtual int read();
    virtual int available();
    virtual void flush();
    operator bool()
    {
        return m_rxValid || m_txValid;
    }

    void enableRx(bool on);

    void rxRead();

    bool listen()
    {
        enableRx(true);
        return true;
    }
    void end()
    {
        stopListening();
    }
    bool isListening()
    {
        return m_rxEnabled;
    }
    bool stopListening()
    {
        enableRx(false);
        return true;
    }

    using Print::write;

private:
    bool isValidGPIOpin(uint8_t pin);

    int m_rxPin, m_txPin, m_txEnablePin;
    bool m_rxValid, m_rxEnabled;
    bool m_txValid, m_txEnabled;
    bool m_invert, m_overflow;
    uint32_t m_bitTime, rx_bit_time;
    volatile uint32_t m_inPos, m_outPos;
    int m_buffSize;
    uint8_t *m_buffer;
};

#define SW_SERIAL_UNUSED_PIN -1

#endif