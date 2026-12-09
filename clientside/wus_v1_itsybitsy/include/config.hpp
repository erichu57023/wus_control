#pragma once

#include "external/TUSS4470.hpp"
#include <etl/string_view.h>

// Global optimization flags
#define RUNS_ONCE __attribute__((cold, optimize("Os")))

// External clock frequency (Hz)
inline constexpr uint32_t MASTER_CLOCK_EXT = 25000000; 

// Pin definitions
inline constexpr uint8_t PIN_TO_GPIO[26] = {25, 24, 34,  6, 29, 27, 41, 40,  8,  7,  // Arduino pins 0-9
                                             5, 26, 11, 12,  4, 30, 28, 31,  2,  3,  // Arduino pins 10-19
                                           255, 16, 14, 20, 15, 13};                 // Arduino pins 20-25

inline constexpr uint8_t DOTSTAR_SPI_CLK  = 6;
inline constexpr uint8_t DOTSTAR_SPI_MOSI = 8;
inline constexpr uint8_t LED_PIN          = PIN_TO_GPIO[3];
inline constexpr uint8_t CS_TUSS4470      = PIN_TO_GPIO[12]; // GPIO id for the TUSS4470
inline constexpr uint8_t CS_AD9833        = PIN_TO_GPIO[13]; // GPIO id for the AD9833
inline constexpr uint8_t CS_BURST_CONTROL = PIN_TO_GPIO[14]; // pin that controls bursting of the TUSS4470


// GATT Service UUIDs
namespace ServiceUUID {
    enum Type : uint16_t {
        CONSTANT = 0xE8A5,
        MUTABLE  = 0x56F8
    };
};

// GATT Characteristic UUIDs for each setting
namespace ConstSetUUID {
    enum Type : uint16_t {
        CS_TUSS4470     = 0x288B,
        CS_AD9833       = 0x98CE,
        CS_BURST_CTRL   = 0x48FA,
        REGULATED_MODE  = 0x3883,
        PRE_DRIVER_MODE = 0xF1E6,
        CURRENT_MODE    = 0x07C0,
        IO_MODE         = 0x20FC,
        VOLTAGE         = 0x99A1,
    };
};

namespace MutSetUUID {
    enum Type : uint16_t {
        ENABLE          = 0xE65F,
        PULSE_CT        = 0x162E,
        FREQUENCY       = 0xEA86,
        TIMEOUT         = 0x61D0,
        BURST_PD        = 0x6D6F,
        STIM_PD         = 0xD067,
        BURST_DC        = 0x7AD9,
        STIM_DC         = 0xCDE8,
        DC_SEQ          = 0x6F3C
    };
    inline constexpr uint16_t NONE = 0;
};

// regulated mode, turns on TUSS4470 internal voltage regulator
inline constexpr RegulatedMode::Type REGULATED_MODE = RegulatedMode::ON;

// pre-driver mode, use only if driving external transistors with the TUSS4470
inline constexpr PreDriverMode::Type PRE_DRIVER_MODE = PreDriverMode::ON;

// output voltage (only matters if internal regulator is on) (minimum 5, maximum 20)
inline constexpr uint8_t VOLTAGE = 5;

// current mode, used to charge the capacitor if using regulated mode
inline constexpr CurrentMode::Type CURRENT_MODE = CurrentMode::HI;

// IO mode, check TUSS4470 datasheet for more info 
inline constexpr IOMode::Type IO_MODE = IOMode::MODE1;

// maximum length allowed for sequences
inline constexpr size_t MAX_SEQ_LEN = 128;


/* Default values */
namespace Default {
    // advertised device name
    inline constexpr etl::string_view DEVICE_NAME = "WUS Client";

    // fundamental frequency in Hz
    inline constexpr float     FREQUENCY = 600e3;

    // maximum duration of burst stimulation in MILLIseconds
    inline constexpr uint32_t  TIMEOUT = 10e3;

    // burst period in MICROseconds
    inline constexpr uint32_t  BURST_PD = 5e3;

    // burst duty cycle percentage 0-100, ONLY matters if PULSE_COUNT = 0; must not be 0
    inline constexpr float     BURST_DC = 50.0;

    // number of pulses per burst; continuous if set to 0; maximum of 63
    inline constexpr uint8_t   PULSE_COUNT = 0;

    // stimulation period in MICROseconds
    inline constexpr uint32_t  STIM_PD = 5e6;

    // stimulation duty cycle percentage 0-100; must not be 0
    inline constexpr float     STIM_DC = 50.0;

    // arbitrary 8-bit waveform; max length 256; should end with 0; default tukey32
    // if length <= 1, its value is ignored and waveform smoothing is disabled
    inline constexpr uint8_t   DC_SEQ_VALS[] = {
        10,  37,  79, 128, 176, 218, 245, 255, 
        255, 255, 255, 255, 255, 255, 255, 255, 
        255, 255, 255, 255, 255, 255, 255, 255, 
        245, 218, 176, 128,  79,  37,  10,   0  
    };
}
