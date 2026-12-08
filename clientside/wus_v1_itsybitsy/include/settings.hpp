#pragma once

#include "config.hpp"
#include "external/TUSS4470.hpp"
#include <iterator>
#include <etl/vector.h>
#include <etl/variant.h>
#include <etl/utility.h>

using DCSequence = etl::vector<uint8_t, MAX_SEQ_LEN>;
using SettingPtr = etl::variant<etl::monostate, const bool*, const uint8_t*, const uint32_t*, const float*, etl::ivector<uint8_t>*>;

// Global settings store
namespace Settings {
    // Constant instance variables
    inline constexpr uint8_t voltage          = VOLTAGE;
    inline constexpr uint8_t cs_tuss4470      = CS_TUSS4470;
    inline constexpr uint8_t cs_ad9833        = CS_AD9833;
    inline constexpr uint8_t cs_burst_control = CS_BURST_CONTROL;
    inline constexpr uint8_t io_mode          = IO_MODE;
    inline constexpr bool    regulated_mode   = REGULATED_MODE;
    inline constexpr bool    current_mode     = CURRENT_MODE;
    inline constexpr bool    pre_driver_mode  = PRE_DRIVER_MODE;

    // Mutable instance variables
    inline uint8_t    pulse_count = Default::PULSE_COUNT;
    inline uint32_t   timeout     = Default::TIMEOUT;
    inline uint32_t   burst_pd    = Default::BURST_PD;
    inline uint32_t   stim_pd     = Default::STIM_PD;
    inline float      burst_dc    = Default::BURST_DC;
    inline float      stim_dc     = Default::STIM_DC;
    inline float      frequency   = Default::FREQUENCY;
    inline DCSequence dc_seq{std::begin(Default::DC_SEQ_VALS), std::end(Default::DC_SEQ_VALS)};

    // Update helpers
    inline uint16_t stagedUpdate = MutSetUUID::NONE;
    void updateFromBytes(uint16_t updateKey, const uint8_t* dataBytes, size_t dataLen);
    
    // Retrieval helpers
    constexpr SettingPtr getSettingPtr(uint16_t uuid) {
        using etl::as_const;
        switch (uuid) {
            case ConstSetUUID::CS_TUSS4470:     return &as_const(cs_tuss4470);
            case ConstSetUUID::CS_AD9833:       return &as_const(cs_ad9833);
            case ConstSetUUID::CS_BURST_CTRL:   return &as_const(cs_burst_control);
            case ConstSetUUID::REGULATED_MODE:  return &as_const(regulated_mode);
            case ConstSetUUID::PRE_DRIVER_MODE: return &as_const(pre_driver_mode);
            case ConstSetUUID::CURRENT_MODE:    return &as_const(current_mode);
            case ConstSetUUID::IO_MODE:         return &as_const(io_mode);
            case ConstSetUUID::VOLTAGE:         return &as_const(voltage);
            case MutSetUUID::PULSE_CT:          return &as_const(pulse_count);
            case MutSetUUID::FREQUENCY:         return &as_const(frequency);
            case MutSetUUID::TIMEOUT:           return &as_const(timeout);
            case MutSetUUID::BURST_PD:          return &as_const(burst_pd);
            case MutSetUUID::BURST_DC:          return &as_const(burst_dc);
            case MutSetUUID::STIM_PD:           return &as_const(stim_pd);
            case MutSetUUID::STIM_DC:           return &as_const(stim_dc);
            case MutSetUUID::DC_SEQ:            return static_cast<etl::ivector<uint8_t>*>(&dc_seq);
            default: return etl::monostate{}; break;
        }
    }
};
