/*
   TUSS4470.cpp - Library for controlling ultrasound burst excitation with TUSS4470. Listening is not supported.
   Author: Eric Hu, 1/10/2022
*/

#include "TUSS4470.h"
#include <SPI.h>
#include "nrf.h"
#include "nrf_gpio.h"
#include "setting_manager.h"

// Create a TUSS4470 object
TUSS4470 :: TUSS4470(uint8_t CSpin) {
  // Chip select pin to enable SPI (active low)
  _CSpin = itsybitsy_pin_to_gpio[CSpin];
  nrf_gpio_cfg_output(_CSpin);
  nrf_gpio_pin_set(_CSpin);

  _drvVoltage = 0;
  _drvCurrent = CurrentMode::LO;
  _drvHiZ = HiZType::ON;
  _standbyMode = StandbyMode::ON;
  _pulseCount = 0;
  _ioMode = IOMode::MODE0;
  _preDriver = PreDriverMode::OFF;
}

// ----------------------------- General functions ----------------------------- //

void TUSS4470 :: begin() {}

void TUSS4470 :: reset() {
  for (int i = 0; i < 10; i++) {
    controlRegister(CommandType::WRITE, RESET_ADDS[i], RESET_DATA[i]);
  }
  _drvVoltage = 0;
  _drvCurrent = CurrentMode::LO;
  _drvHiZ = HiZType::ON;
  _standbyMode = StandbyMode::ON;
  _pulseCount = 0;
  _ioMode = IOMode::MODE0;
}

void TUSS4470 :: disableRegulation() {
  _drvHiZ = HiZType::ON;
  updateVDRVRegister();
}

void TUSS4470 :: enableRegulation() {
  _drvHiZ = HiZType::OFF;
  updateVDRVRegister();
}

void TUSS4470 :: disablePreDriver() {
  _preDriver = PreDriverMode::OFF;
  updateBurstPulseRegister();
}

void TUSS4470 :: enablePreDriver() {
  _preDriver = PreDriverMode::ON;
  updateBurstPulseRegister();
}

void TUSS4470 :: disableStandbyMode() {
  _standbyMode = StandbyMode::OFF;
  updateTOFConfigRegister();
}

void TUSS4470 :: enableStandbyMode() {
  _standbyMode = StandbyMode::ON;
  updateTOFConfigRegister();
}

void TUSS4470 :: disableSleepMode() {
  disableStandbyMode();
}

void TUSS4470 :: enableSleepMode() {
  _standbyMode = StandbyMode::SLEEP;
  updateTOFConfigRegister();
}

void TUSS4470 :: set(uint8_t voltage, CurrentMode current, IOMode mode, uint8_t pulse_count) {
  setVoltage(voltage);
  setCurrent(current);
  setIOMode(mode);
  setPulseCount(pulse_count);
}

void TUSS4470 :: setVoltage(uint8_t volt) {
  volt = (volt < 5) ? 0 : (volt - 5); // Set to 0 if under 5
  volt &= 0xF;  // Only count last 4 bits
  _drvVoltage = volt;
  updateVDRVRegister();
}

void TUSS4470 :: setCurrent(CurrentMode curr) {
  _drvCurrent = curr;
  updateVDRVRegister();
}

void TUSS4470 :: setIOMode(IOMode mode) {
  _ioMode = mode;
  updateDevConfigRegister();
}

void TUSS4470 :: setPulseCount(uint8_t count) {
  count &= 0x3F; // Only count last 6 bits
  _pulseCount = count;
  updateBurstPulseRegister();
}


// ----------------------------- Private functions ----------------------------- //

void TUSS4470 :: updateVDRVRegister() {
  // Serial.println("VDRV");
  uint8_t data = (static_cast<uint8_t>(_drvHiZ) << 5) + (static_cast<uint8_t>(_drvCurrent) << 4) + _drvVoltage;
  controlRegister(CommandType::WRITE, 0x16, data);
}

void TUSS4470 :: updateBurstPulseRegister() {
  // Serial.println("BurstPulse");
  uint8_t data = _pulseCount;
  if (_preDriver == PreDriverMode::ON) {data += 0x40;}
  controlRegister(CommandType::WRITE, 0x1A, data);
}

void TUSS4470 :: updateTOFConfigRegister() {
  // Serial.println("TOFConfig");
  uint8_t data = static_cast<uint8_t>(_standbyMode) << 6;
  controlRegister(CommandType::WRITE, 0x1B, data);
}

void TUSS4470 :: updateDevConfigRegister() {
  // Serial.println("DevConfig");
  uint8_t data = static_cast<uint8_t>(_ioMode);
  controlRegister(CommandType::WRITE, 0x14, data);
}

void TUSS4470 :: controlRegister(CommandType rw, byte address, byte data) {
  address &= 0x3F;
  uint16_t comm = static_cast<uint16_t>(rw);
  comm += ((uint16_t)address << 9);
  comm += data;
  if (!findParity16(comm)) {comm += 0x0100;}

  transferCommand(comm);
}

bool TUSS4470 :: findParity16(uint16_t num) {
  num ^= num >> 8;
  num ^= num >> 4;
  num ^= num >> 2;
  num ^= num >> 1;
  return num & 1;
}

void TUSS4470 :: transferCommand(uint16_t data16) {
  SPI.beginTransaction(SPISettings(500000, MSBFIRST, SPI_MODE1));
  nrf_gpio_pin_clear(_CSpin);        // csPin LOW
  // uint16_t rec16 = SPI.transfer16(data16);
  (void) SPI.transfer16(data16);
  nrf_gpio_pin_set(_CSpin);          // csPin HIGH 
  
  // Serial.println(data16, BIN);
  // Serial.println(rec16, BIN);
  // Serial.println();
}
