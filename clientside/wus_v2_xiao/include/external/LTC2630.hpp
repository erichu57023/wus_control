#pragma once
#include <SPI.h>

enum class BitWidth   : uint8_t {BW12 = 12, BW10 = 10, BW8 = 8};
enum class VoltModel  : bool    {L = false, H = true};
enum class ResetLevel : bool    {ZERO = false, MID = true};

constexpr uint32_t LTC2630_SPI_CLK_HZ = 8000000;

class LTC2630 {
public:
    explicit LTC2630(uint8_t csGPIO, BitWidth bw = BitWidth::BW12, 
                    VoltModel vm = VoltModel::L, ResetLevel rl=ResetLevel::MID) : 
                csGPIO(csGPIO),
                bitWidth(bw), 
                vMax(static_cast<bool>(vm) ? 4.096 : 2.5), 
                voltageOut(static_cast<bool>(rl) ? vMax/2 : 0),
                voltageQueued(voltageOut) {};
    
    void begin();
    void queue(float voltage);
    void push();
    void push(float voltage);
    void useInternalReference();
    void useExternalReference();
    void powerUp();
    void powerDown();

    inline float getVoltageQueued() { return this->voltageQueued; }
    inline float getVoltageOut() { return this->voltageOut; }
    inline bool  isPowered() { return this->powered; }

private:
    const uint8_t csGPIO;
    const BitWidth bitWidth;
    const float vMax;
    float voltageOut;
    float voltageQueued;
    bool intRef = true;  // Chip uses internal reference by default
    bool powered = true; // Chip is powered by default
    enum class Command : uint8_t {
        WRITE       = 0b00000000,
        UPDATE      = 0b00010000,
        WRITE_UPDT  = 0b00110000,
        POWER_DOWN  = 0b01000000,
        SET_INT_REF = 0b01100000,
        SET_EXT_REF = 0b01110000
    };
    void transferCommand(LTC2630::Command cmd, uint16_t data = 0);

    constexpr uint16_t voltsToReg(float voltage) {
        voltage = constrain(voltage, 0, vMax);
        uint16_t maxRegPlus1 = 1 << static_cast<uint8_t>(bitWidth);
        uint16_t regValue = round(voltage / vMax * maxRegPlus1);
        return constrain(regValue, 0, maxRegPlus1 - 1);
    }

    static inline SPISettings spiSettings{LTC2630_SPI_CLK_HZ, MSBFIRST, SPI_MODE0};  
};
