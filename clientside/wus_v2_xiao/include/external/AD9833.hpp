// Modified from AD9833.h by 
// Bill Williams <wlwilliams1952@gmail.com, github/BillWilliams1952>

#pragma once

#include <nrf_gpio.h>
#include <SPI.h>

constexpr uint32_t AD9833_SPI_CLK_HZ = 16000000;

#define RESET_CMD			0x0100		// Reset enabled (also CMD RESET)
#define SLEEP_MODE			0x00C0		// Both DAC and Internal Clock
#define DISABLE_DAC			0x0040
#define	DISABLE_INT_CLK		0x0080

#define PHASE_WRITE_CMD		0xC000		// Setup for Phase write
#define PHASE1_WRITE_REG	0x2000		// Which phase register
#define FREQ0_WRITE_REG		0x4000		// 
#define FREQ1_WRITE_REG		0x8000
#define PHASE1_OUTPUT_REG	0x0400		// Output is based off REG0/REG1
#define FREQ1_OUTPUT_REG	0x0800		// ditto

enum class Register : uint8_t { R0, R1 };
enum class Waveform : uint16_t { SINE, TRIANGLE, SQUARE };


class AD9833 {
public:
	explicit AD9833(uint8_t csGPIO, float refFreq = 25000000) :
		csGPIO(csGPIO),
		refFreq(refFreq) {};
	
	void begin(); // Must be the first command after instantiation

	void set(Waveform waveType, Register freqReg, const float freqHz,
			 Register phaseReg = Register::R0, const float phaseDegrees = 0.0);
	void setWaveform (Waveform waveType);
	void setOutputSource (Register freqReg, Register phaseReg = Register::R0);
	void setFrequency(Register freqReg, const float freqHz);
	void setPhase(Register phaseReg, const float phaseDegrees);

	float getFrequency(Register reg);
	float getPhase(Register reg);

	void enableOutput();
	void disableOutput();

	void enterSleep();
	void exitSleep();

	void enableDAC();
	void disableDAC();

	void enableInternalClock();
	void disableInternalClock();

private:
	const uint8_t csGPIO;
	const float refFreq;
	bool outputEnabled 	= false;
	bool dacDisabled 	= false;
	bool intClkDisabled = false;
	
	float freq0  = 1000.;
	float freq1  = 1000.;
	float phase0 = 0.;
	float phase1 = 0.;
	Waveform waveType{Waveform::SINE};
	Register activeFreq{Register::R0};
	Register activePhase{Register::R0};

	bool divEnabled0	= false;
	bool divEnabled1	= false;
	uint16_t ctrlReg   = 0;
	uint32_t freqReg0  = 0;
	uint32_t freqReg1  = 0;
	uint16_t phaseReg0 = 0;
	uint16_t phaseReg1 = 0;

	void reset();
	void transfer(uint16_t data);
	inline static SPISettings spiSettings{AD9833_SPI_CLK_HZ, MSBFIRST, SPI_MODE2};
};
