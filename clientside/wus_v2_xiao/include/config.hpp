#pragma once

#include <Arduino.h>
#include <etl/string_view.h>

// Global optimization flags
#define RUNS_ONCE __attribute__((cold, optimize("Os")))

// External clock frequency (Hz)
inline constexpr uint32_t MASTER_CLOCK_EXT = 25000000; 

// Pin definitions
inline constexpr uint8_t PIN_TO_GPIO[14] = { 2,  3, 28, 29,  4, 5, 43,   // Arduino pins 0-6
                                            44, 45, 46, 47, 26, 6, 30 }; // Arduino pins 7-13
inline constexpr uint8_t LED_RED_GPIO    = PIN_TO_GPIO[LED_RED];
inline constexpr uint8_t LED_GRN_GPIO    = PIN_TO_GPIO[LED_GREEN];
inline constexpr uint8_t LED_BLU_GPIO    = PIN_TO_GPIO[LED_BLUE];
inline constexpr uint8_t CS_FBX_GPIO     = PIN_TO_GPIO[0]; // GPIO id for the current-injector DAC chip select
inline constexpr uint8_t CS_AD9833_GPIO  = PIN_TO_GPIO[2]; // GPIO id for the AD9833 chip select
inline constexpr uint8_t PWR_ENABLE_GPIO = PIN_TO_GPIO[1]; // GPIO id for external component enable
inline constexpr uint8_t PWR_GOOD_GPIO   = PIN_TO_GPIO[2]; // GPIO id for power good detection
inline constexpr uint8_t BURST_PWM_GPIO  = PIN_TO_GPIO[6]; // GPIO id for the burst control pwm output
inline constexpr uint8_t SHUTDOWN_PIN    = 7;              // Arduino pin # for shutdown detection pin
inline constexpr uint8_t SHUTDOWN_GPIO   = PIN_TO_GPIO[7]; // GPIO id for shutdown detection pin

// Voltage bounds for normal operation
inline constexpr float MIN_AMP_VOLTAGE = 2.5;
inline constexpr float MAX_AMP_VOLTAGE = 12.0;

// Feedback resistor values
inline constexpr float R_FEEDBACK  = 80000;
inline constexpr float R_INJECTION = 20000;

// Equation to calculate FBX injection voltage from the desired rail voltage;
inline constexpr float getFBXVoltage(float railVoltage) {
    return 1.204 - (railVoltage - 1.204 - R_FEEDBACK * 83.3e-6) * R_INJECTION / R_FEEDBACK;
}

// GATT Service UUIDs
inline uint16_t ServiceUUID = 0x56F8;

// GATT Characteristic UUIDs for each setting
namespace MutSetUUID {
    enum Type : uint16_t {
        ENABLE          = 0xE65F,
        VOLTAGE         = 0x99A1,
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

// Maximum length allowed for sequences
inline constexpr size_t MAX_SEQ_LEN = 128;

/* Default values */
namespace Default {
    // advertised device name
    inline constexpr etl::string_view DEVICE_NAME = "WUS Client";

    // output voltage (minimum 2.5, maximum 12)
    inline constexpr float     VOLTAGE = 2.5;

    // fundamental frequency in Hz
    inline constexpr float     FREQUENCY = 600e3;

    // maximum duration of burst stimulation in MILLIseconds
    inline constexpr uint32_t  TIMEOUT = 10e3;

    // burst period in MICROseconds
    inline constexpr uint32_t  BURST_PD = 5e3;

    // burst duty cycle percentage 0-100, ONLY matters if PULSE_COUNT = 0; must not be 0
    inline constexpr float     BURST_DC = 50.0;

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
