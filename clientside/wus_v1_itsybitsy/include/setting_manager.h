#pragma once

#include "TUSS4470.h"
#include "DEFAULT_SETTINGS.h"
#include <vector>

#define arraysize(A) (sizeof(A)/sizeof(A[0]))

constexpr uint8_t itsybitsy_pin_to_gpio[26] = {25, 24, 34,  6, 29, 27, 41, 40,  8,  7,  // Arduino pins 0-9
                                                5, 26, 11, 12,  4, 30, 28, 31,  2,  3,  // Arduino pins 10-19
                                              255, 16, 14, 20, 15, 13};                 // Arduino pins 20-25

enum class MutableSetting : uint16_t {
    NO_CHG = 0,
    PULSECT_CHG = PULSE_CT_UUID,
    FREQ_CHG = FREQUENCY_UUID, 
    TOUT_CHG = TIMEOUT_UUID,
    BURSTPD_CHG = BURST_PD_UUID, 
    BURSTDC_CHG = BURST_DC_UUID, 
    STIMPD_CHG = STIM_PD_UUID, 
    STIMDC_CHG = STIM_DC_UUID, 
    DCSEQ_CHG = DCSEQ_UUID
};

class DCSequence {
    private:
        std::array<uint8_t, 256> _data{};
        std::size_t _size = 0;

    public:
        bool copy_from(const uint8_t* dataPtr, const size_t len) noexcept {
            if (len > 256) { return false; }
            
        }
        
}

struct SettingUpdate {
    MutableSetting key;
    union {
        uint32_t valLong;
        uint8_t valByte;
        float valFloat;
        DCSequence dcSeq;
    };
};

class SettingManager {
    public:
        // Default constructor/destructor
        SettingManager();
        ~SettingManager() = default;
        SettingManager(const SettingManager&)               = delete; // copy construction
        SettingManager& operator=(const SettingManager&)    = delete; // copy assignment
        SettingManager(SettingManager&&)                    = delete; // move construction
        SettingManager& operator=(SettingManager&&)         = delete; // move assignment

        // Constant instance variables
        static const uint8_t       voltage          = VOLTAGE;
        static const uint8_t       cs_tuss4470      = CS_TUSS4470;
        static const uint8_t       cs_ad9833        = CS_AD9833;
        static const uint8_t       cs_burst_control = CS_BURST_CONTROL;
        static const RegulatedMode regulated_mode   = REGULATED_MODE;
        static const IOMode        io_mode          = IO_MODE;
        static const CurrentMode   current_mode     = CURRENT_MODE;      
        static const PreDriverMode pre_driver_mode  = PRE_DRIVER_MODE;

        // Mutable instance variables
        static uint8_t    pulse_count;
        static float      frequency;
        static uint32_t   timeout;
        static uint32_t   burst_pd;
        static uint32_t   stim_pd;
        static float      burst_dc;
        static float      stim_dc;
        static DCSequence dc_seq;

        static SettingUpdate updateQueue;
};
