// Modified from AD9833.cpp by 
// Bill Williams <wlwilliams1952@gmail.com, github/BillWilliams1952>

#include "external/AD9833.hpp"
#include <hal/nrf_gpio.h>

void AD9833 :: begin() {
	SPI.begin();
    nrf_gpio_cfg_output(this->csGPIO); // Configure CS pin as output
    nrf_gpio_pin_set(this->csGPIO);    // Default HIGH
	delay(50);
	disableOutput();
}


void AD9833 :: set(Waveform waveType, float freqHz, float phaseDegrees,
             	   Register freqReg, Register phaseReg) {
    setFrequency(freqHz, freqReg);
	setPhase(phaseDegrees, phaseReg);
	setWaveform(waveType);
	setOutputSource(freqReg, phaseReg);
}

void AD9833 :: setFrequency(float freqHz, Register freqReg) {
	// Limit valid values to Nyquist frequency
	freqHz = constrain(freqHz, 0.0, this->refFreq / 2);

	// Save frequency to instance
	uint32_t* freqRegPtr;
	uint16_t targetRegSelector;
	if (freqReg == Register::R0) {
		this->freq0 = freqHz;
		freqRegPtr = &this->freqReg0;
		targetRegSelector = 1 << 14; 	// MSBs = 01XX
	} else {
		this->freq1 = freqHz;
		freqRegPtr = &this->freqReg1;
		targetRegSelector = 1 << 15;	// MSBs = 10XX
	}

	// Calculate frequency word as a 28-bit value
	uint16_t upper14Former = *freqRegPtr >> 14;
	uint16_t lower14Former = *freqRegPtr & 0x3FFF;
	uint32_t freqWord = round(freqHz / this->refFreq * (1 << 28));
	uint16_t upper14 = freqWord >> 14;
	uint16_t lower14 = freqWord & 0x3FFF;
	*freqRegPtr = freqWord; // Save register value to instance

	// Send update commands
	bool coarse = upper14Former != upper14;
	bool fine = lower14Former != lower14;
	if (coarse && fine) {
		// Set both halves of the register
		uint16_t txQueue[3] = {
			static_cast<uint16_t>(this->control | (1 << 13)),  // MSBs = 001X
			static_cast<uint16_t>(lower14 | targetRegSelector),
			static_cast<uint16_t>(upper14 | targetRegSelector)
		};
		transfer(txQueue, 3);
	} else if (fine) {
		// Set lower half only
		uint16_t txQueue[3] = {
			this->control,				// MSBs = 0000
			static_cast<uint16_t>(lower14 | targetRegSelector)
		};
		transfer(txQueue, 2);				
	} else if (coarse) {
		// Set upper half only
		uint16_t txQueue[3] = {
			static_cast<uint16_t>(this->control | (1 << 12)),  // MSBs = 0001
			static_cast<uint16_t>(upper14 | targetRegSelector)
		};
		transfer(txQueue, 2);
	}
}

void AD9833 :: setPhase(float phaseDegrees, Register phaseReg) {
	// Convert phase to a valid value
	phaseDegrees = fmod(phaseDegrees,360);
	if (phaseDegrees < 0) {
		phaseDegrees += 360;
	}
	
	// Save phase to instance
	uint16_t targetRegSelector;
	uint16_t* regPtr;
	if (phaseReg == Register::R0) {
		phase0 = phaseDegrees;
		targetRegSelector = (6 << 13);
		regPtr = &this->phaseReg0;
	} else {
		phase1 = phaseDegrees;
		targetRegSelector = (7 << 13);
		regPtr = &this->phaseReg1;
	}
	uint16_t phase12 = round(phaseDegrees / 360 * 4096);
	if (*regPtr == phase12) { return; }
	*regPtr = phase12;

	// Send update command
	transfer(phase12 | targetRegSelector);  	 	// MSBs = 110 or 111
}

void AD9833 :: setWaveform(Waveform waveType) {
	this->control &= ~0b111111; // Clear the last 6 bits of control register
	switch (waveType) {
		using enum Waveform;
		case SINE:
			break; // OPBITEN: 0, DIV2: 0, MODE: 0
		case TRIANGLE:
			this->control |= 0b000010; // OPBITEN: 0, DIV2: 0, MODE: 1
			break;
		case SQUARE:
			this->control |= 0b101000; // OPBITEN: 1, DIV2: 1, MODE: 0
			break;
		case HALF_SQUARE:
			this->control |= 0b100000; // OPBITEN: 1, DIV2: 0, MODE: 0
			break;
	}
	transfer(this->control);
}

void AD9833 :: setOutputSource(Register freqReg, Register phaseReg) {
	uint16_t regSelect = (static_cast<uint16_t>(freqReg) << 11) + (static_cast<uint16_t>(phaseReg) << 10);
	this->control = (this->control & ~(0x0C00)) | regSelect;
	transfer(this->control);
}


float AD9833 :: getFrequency(Register reg) {
	return static_cast<bool>(reg) ? this->freq1 : this->freq0;
}
float AD9833 :: getPhase(Register reg) {
	return static_cast<bool>(reg) ? this->phase1 : this->phase0;
}


void AD9833 :: enableOutput() {
	this->control &= ~(1 << 8);	// RESET: 0
	transfer(this->control);
}
void AD9833 :: disableOutput() {
	this->control |= (1 << 8);	// RESET: 1
	transfer(this->control);
}


void AD9833 :: enableDAC() {
	this->control &= ~(1 << 6);	// SLEEP12: 0
	transfer(this->control);
}
void AD9833 :: disableDAC() {
	this->control |= (1 << 6);	// SLEEP12: 1
	transfer(this->control);
}


void AD9833 :: enableInternalClock() {
	this->control &= ~(1 << 7);	// SLEEP1: 0
	transfer(this->control);
}
void AD9833 :: disableInternalClock() {
	this->control |= (1 << 7);	// SLEEP1: 1
	transfer(this->control);
}

void AD9833 :: transfer(uint16_t data) {
	transfer(&data, 1);
}

void AD9833 :: transfer(uint16_t* dataQueue, size_t len) {
	// Convert data to a buffer for quicker transfer
	uint8_t bufBigEndian[len * 2];
	for (uint8_t i = 0; i < len; i++) {
		bufBigEndian[i * 2] 	= dataQueue[i] >> 8;	 // MSBs first
		bufBigEndian[i * 2 + 1] = dataQueue[i] & 0x00FF; // LSBs next
	}
	transfer(bufBigEndian, len * 2);
}

void AD9833 :: transfer(uint8_t* dataBuf, size_t len) {
	SPI.beginTransaction(this->spiSettings);
	nrf_gpio_pin_clear(csGPIO);	// Chip select
	SPI.transfer(dataBuf, len);
	nrf_gpio_pin_set(csGPIO);	// Chip deselect
	SPI.endTransaction();
}
