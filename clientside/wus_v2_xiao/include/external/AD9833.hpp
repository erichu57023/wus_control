#pragma once

#include <SPI.h>

constexpr uint32_t AD9833_SPI_CLK_HZ = 8000000;
enum class Register : bool { R0=false, R1=true };
enum class Waveform : uint16_t { SINE, TRIANGLE, SQUARE, HALF_SQUARE };

class AD9833 {
public:
    explicit AD9833(uint8_t csGPIO, float refFreq = 25000000) :
        csGPIO(csGPIO),
        refFreq(refFreq) {};
    
    void begin(); // Must be the first command after instantiation

    // Waveform configuration. These will not take effect until the 
    void set(Waveform waveType, float freqHz, float phaseDegrees = 0.0,
             Register freqReg = Register::R0, Register phaseReg = Register::R0);
    void setFrequency(float freqHz, Register freqReg = Register::R0);
    void setPhase(float phaseDegrees, Register phaseReg = Register::R0);
    void setWaveform(Waveform waveType);
    void setOutputSource(Register freqReg, Register phaseReg);

    float getFrequency(Register reg = Register::R0);
    float getPhase(Register reg = Register::R0);

    // Control outputs
    void enableOutput();
    void disableOutput();

    // DAC can be freely disabled to save power if using SQUARE or HALF_SQUARE waveforms
    void enableDAC();
    void disableDAC();

    // Disable to save power when output is not needed
    void enableInternalClock();
    void disableInternalClock();

private:
    inline static SPISettings spiSettings{AD9833_SPI_CLK_HZ, MSBFIRST, SPI_MODE2};
    const uint8_t csGPIO;
    const float refFreq;
    
    float freq0{0}, freq1{0};
    float phase0{0}, phase1{0};
    
    uint16_t control{0};
    uint32_t freqReg0{0}, freqReg1{0};
    uint16_t phaseReg0{0}, phaseReg1{0};

    void transfer(uint16_t data);                    // Single value transfer
    void transfer(uint16_t* dataQueue, size_t len);  // Batched transfer
    void transfer(uint8_t* dataBuf, size_t len);     // Base buffer transfer
};
