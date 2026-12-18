#include "external/LTC2630.hpp"

void LTC2630 :: begin() {
    SPI.begin();
    nrf_gpio_cfg_output(this->csGPIO); // Configure CS pin as output
    nrf_gpio_pin_set(this->csGPIO);    // Default HIGH
}

void LTC2630 :: queue(float voltage) {
    transferCommand(LTC2630::Command::WRITE, voltsToReg(voltage));
    this->voltageQueued = voltage;
}

void LTC2630 :: push(void) { 
    transferCommand(LTC2630::Command::UPDATE);
    this->voltageOut = this->voltageQueued;
    this->powered = true;
}
void LTC2630 :: push(float voltage) {
    transferCommand(LTC2630::Command::WRITE_UPDT, voltsToReg(voltage));
    this->voltageOut = this->voltageQueued = voltage;
    this->powered = true;
}

void LTC2630 :: useInternalReference(void) {
    transferCommand(LTC2630::Command::SET_INT_REF);
}

void LTC2630 :: useExternalReference(void) {
    transferCommand(LTC2630::Command::SET_EXT_REF);
}

void LTC2630 :: powerUp(void) { 
    this->push();
}

void LTC2630 :: powerDown(void) {
    transferCommand(LTC2630::Command::POWER_DOWN);
    this->powered = false;
}

void LTC2630 :: transferCommand(LTC2630::Command cmd, uint16_t data) {
    data <<= (16 - static_cast<uint8_t>(bitWidth)); // Shift data into MSB
    uint8_t bufBigEndian[3] = {
        static_cast<uint8_t>(cmd),           // Transfer command byte
        static_cast<uint8_t>((data & 0xFF00) >> 8),     // MSBs first
        static_cast<uint8_t>(data & 0x00FF)  // LSBs next
	};
    SPI.beginTransaction(spiSettings);
    nrf_gpio_pin_clear(this->csGPIO); // Chip select
    SPI.transfer(bufBigEndian, 3);
    nrf_gpio_pin_set(this->csGPIO);   // Chip deselect
    SPI.endTransaction();
}
