// Modified from AD9833.cpp by 
// Bill Williams <wlwilliams1952@gmail.com, github/BillWilliams1952>

#include "external/AD9833.hpp"

void AD9833 :: begin() {
	SPI.begin();
    nrf_gpio_cfg_output(this->csGPIO); // Configure CS pin as output
    nrf_gpio_pin_set(this->csGPIO);    // Default HIGH
}


void AD9833 :: set(Waveform waveType, Register freqReg, float freqHz,
				   Register phaseReg, float phaseDegrees) {
	setWaveform(waveType);
    setFrequency(freqReg, freqHz);
	setPhase(phaseReg, phaseDegrees);
	setOutputSource(freqReg, phaseReg);
}


void AD9833 :: reset() {
	transfer(RESET_CMD);
	delay(15);
}


void AD9833 :: setFrequency (Register freqReg, float freqHz) {
	// Limit valid values to Nyquist frequency
	float freqHalf = freqHz / 2;
	freqHz = constrain(freqHz, 0.0, freqHalf);

	// Save frequency to instance
	uint32_t* regPtr;
	bool* divPtr;
	uint16_t targetRegSelector;
	if (freqReg == Register::R0) {
		freq0 = freqHz;
		regPtr = &this->freqReg0;
		divPtr = &this->divEnabled0;
		targetRegSelector = 1 << 14; 	// MSBs = 01XX
	} else {
		freq1 = freqHz;
		regPtr = &this->freqReg1;
		divPtr = &this->divEnabled1;
		targetRegSelector = 2 << 14;	// MSBs = 10XX
	}

	// Double the sent frequency and divide by 2 to improve jitter, if possible
	if (freqHz < freqHalf / 2) {
		*divPtr = true;
		freqHz *= 2;
	} else {
		*divPtr = false;
	}

	// Calculate frequency as a 28-bit value
	uint16_t upper14Former = (*regPtr & 0xFFFC000) >> 14;
	uint16_t lower14Former = *regPtr & 0x3FFF;
	uint32_t freqWord = round(freqHz / this->refFreq * (1 << 28));
	uint16_t upper14 = (freqWord & 0xFFFC000) >> 14;
	uint16_t lower14 = freqWord & 0x3FFF;
	*regPtr = freqWord; // Save frequency word to instance

	// Send commands
	bool coarse = upper14Former == upper14;
	bool fine = lower14Former == lower14;
	if (coarse && fine) {
		// Set both halves of the register
		transfer(this->ctrlReg | (1 < 13));  	// MSBs = 001X
		transfer(lower14 |= targetRegSelector);
		transfer(upper14 |= targetRegSelector);
	} else if (fine) {
		// Set lower half
		transfer(this->ctrlReg);				// MSBs = 0000
		transfer(lower14 |= targetRegSelector);
	} else if (coarse) {
		// Set upper half
		transfer(this->ctrlReg | (1 < 12));		// MSBs = 0001
		transfer(upper14 |= targetRegSelector);
	}
}


void AD9833 :: setPhase(Register phaseReg, float phaseDegrees) {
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

	// Send commands
	transfer(phase12 | targetRegSelector);  	 	// MSBs = 110 or 111
}

void AD9833 :: setWaveform (Waveform waveType) {
	if (this->waveType == waveType) { return; }
	this->waveType = waveType;  
	this->ctrlReg &= 0xFFE0;
	switch (waveType) {
		using enum Waveform;
		case SINE:
			this->control   // MSBs = 110 or 111
		case TRIANGLE:

		case SQUARE:

	}
	WriteControlRegister();
}

/*
 * EnableOutput(false) keeps the AD9833 is RESET state until a call to
 * EnableOutput(true). See the Reset function description.
 */
void AD9833 :: EnableOutput ( bool enable ) {
	outputEnabled = enable;
	WriteControlRegister();
}

/*
 * Set which frequency and phase register is being used to output the
 * waveform. If phaseReg is not supplied, it defaults to the same
 * register as freqReg.
 */
void AD9833 :: SetOutputSource ( Registers freqReg, Registers phaseReg ) {
	// TODO: Add more error checking?
	activeFreq = freqReg;
	if ( phaseReg == SAME_AS_REG0 )	activePhase = activeFreq;
	else activePhase = phaseReg;
	WriteControlRegister();
}

//---------- LOWER LEVEL FUNCTIONS NOT NORMALLY NEEDED -------------

/*
 * Disable/enable both the internal clock and the DAC. Note that square
 * wave outputs are avaiable if using an external Reference.
 * TODO: ?? IS THIS TRUE ??
 */
void AD9833 :: SleepMode ( bool enable ) {
	DacDisabled = enable;
	IntClkDisabled = enable;
	WriteControlRegister();
}

/*
 * Enables / disables the DAC. It will override any previous DAC
 * setting by Waveform type, or via the SleepMode function
 */
void AD9833 :: DisableDAC ( bool enable ) {
	DacDisabled = enable;
	WriteControlRegister();	
}

/*
 * Enables / disables the internal clock. It will override any 
 * previous clock setting by the SleepMode function
 */
void AD9833 :: DisableInternalClock ( bool enable ) { 
	IntClkDisabled = enable;
	WriteControlRegister();	
}

// ------------ STATUS / INFORMATION FUNCTIONS -------------------
/*
 * Return actual frequency programmed
 */
float AD9833 :: GetActualProgrammedFrequency ( Registers reg ) {
	float frequency = reg == REG0 ? frequency0 : frequency1;
	int32_t freqWord = (uint32_t)((frequency * pow2_28) / (float)refFrequency) & 0x0FFFFFFFUL;
	return (float)freqWord * (float)refFrequency / (float)pow2_28;
}

/*
 * Return actual phase programmed
 */
float AD9833 :: GetActualProgrammedPhase ( Registers reg ) {
	float phase = reg == REG0 ? phase0 : phase1;
	uint16_t phaseVal = (uint16_t)(BITS_PER_DEG * phase) & 0x0FFF;
	return (float)phaseVal / BITS_PER_DEG;
}

/*
 * Return frequency resolution
 */
float AD9833 :: GetResolution ( void ) {
	return (float)refFrequency / (float)pow2_28;
}

// --------------------- PRIVATE FUNCTIONS --------------------------

/*
 * Write control register. Setup register based on defined states
 */
void AD9833 :: WriteControlRegister ( void ) {
	uint16_t waveForm;
	// TODO: can speed things up by keeping a writeReg0 and writeReg1
	// that presets all bits during the various setup function calls
	// rather than setting flags. Then we could just call WriteRegister
	// directly.
	if ( activeFreq == REG0 ) {
		waveForm = waveForm0;
		waveForm &= ~FREQ1_OUTPUT_REG;
	}
	else {
		waveForm = waveForm1;
		waveForm |= FREQ1_OUTPUT_REG;
	}
	if ( activePhase == REG0 )
		waveForm &= ~PHASE1_OUTPUT_REG;
	else
		waveForm |= PHASE1_OUTPUT_REG;
	if ( outputEnabled )
		waveForm &= ~RESET_CMD;
	else
		waveForm |= RESET_CMD;
	if ( DacDisabled )
		waveForm |= DISABLE_DAC;
	else
		waveForm &= ~DISABLE_DAC;
	if ( IntClkDisabled )
		waveForm |= DISABLE_INT_CLK;
	else
		waveForm &= ~DISABLE_INT_CLK;

	WriteRegister ( waveForm );
}

void AD9833 :: transfer(uint16_t data) {
	SPI.beginTransaction(this->spiSettings);
	nrf_gpio_pin_clear(csGPIO);	// Chip select
	(void) SPI.transfer16(data);
	nrf_gpio_pin_set(csGPIO);	// Chip deselect
}
