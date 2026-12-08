/*
   TUSS4470.h - Library for controlling ultrasound burst excitation with TUSS4470. Listening is not supported.
   Author: Eric Hu, 1/10/2022
*/
#pragma once

#include <Arduino.h>
#include <SPI.h>

namespace Command       {enum Type : uint16_t {READ = 0x8000, WRITE = 0x0000};};
namespace CurrentMode   {enum Type : bool {LO = 0, HI = 1};};
namespace HiZType       {enum Type : bool {OFF = 0, ON = 1};};
namespace IOMode        {enum Type : uint8_t {MODE0 = 0, MODE1 = 1, MODE2 = 2, MODE3 = 3};};
namespace PreDriverMode {enum Type : bool {OFF = 0, ON = 1};};
namespace RegulatedMode {enum Type : bool {OFF = 0, ON = 1};};
namespace StandbyMode   {enum Type : uint8_t {OFF = 0, ON = 1, SLEEP = 2};};

constexpr uint8_t RESET_ADDS[] = {0x10, 0x11, 0x12, 0x13, 0x14, 0x16, 0x17, 0x18, 0x1A, 0x1B};
constexpr uint8_t RESET_DATA[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x07, 0x14, 0x00, 0x40};

constexpr uint32_t TUSS4470_SPI_CLK_HZ = 8000000;

class TUSS4470 {
public:
    // Initialize with controller's chip-select pin
    TUSS4470(uint8_t CSpin);

    // Resets the TUSS4470 to its startup defaults
    void reset();

    // Disconnects the regulated VDRV voltage from the power supply
    void disableRegulation();
    
    // Connects the regulated VDRV voltage to the power supply
    void enableRegulation();

    // Disables pre-driver mode 
    void disablePreDriver();
    
    // Enables pre-driver mode 
    void enablePreDriver();

    // Disables standby mode
    void disableStandbyMode();

    // Enables standby mode
    void enableStandbyMode();

    // Disables sleep mode
    void disableSleepMode();

    // Enables sleep mode
    void enableSleepMode();
    
    // Sets voltage, current, IO mode, and pulse count
    void set(uint8_t voltage, CurrentMode::Type current, IOMode::Type mode, uint8_t pulse_count);

    // Sets the VDRV regulated voltage (Min 5, Max 20)
    void setVoltage(uint8_t volt);

    // Sets the VDRV charging current (Allowed: LOW_CURRENT, HIGH_CURRENT)
    void setCurrent(CurrentMode::Type curr);

    // Sets the behavior of the IO pins; see datasheet (Allowed: 0-3)
    void setIOMode(IOMode::Type mode);

    // Sets the number of pulses generated before burst shutoff; continuous if set to 0 (Max 63);
    void setPulseCount(uint8_t count);


private:
    void updateVDRVRegister();
    void updateBurstPulseRegister();
    void updateTOFConfigRegister();
    void updateDevConfigRegister();
    void controlRegister(Command::Type rw, byte address, byte data);
    bool findParity16(uint16_t num);
    void transferCommand(uint16_t data16);

    uint8_t _CSpin, _drvVoltage, _pulseCount;
    PreDriverMode::Type _preDriver;
    CurrentMode::Type _drvCurrent;
    HiZType::Type _drvHiZ;
    StandbyMode::Type _standbyMode;
    IOMode::Type _ioMode;
    SPISettings _spiSettings;
};
