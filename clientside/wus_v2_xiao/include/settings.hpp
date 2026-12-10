#pragma once

#include "config.hpp"
#include <iterator>
#include <etl/vector.h>
#include <etl/variant.h>
#include <etl/utility.h>

using DCSequence = etl::vector<uint8_t, MAX_SEQ_LEN>;
using SettingPtr = etl::variant<etl::monostate, const uint32_t*, const float*, etl::ivector<uint8_t>*>;

// Global settings store
namespace Settings {
    // Mutable instance variables
    inline float    voltage   = Default::VOLTAGE;
    inline uint32_t timeout   = Default::TIMEOUT;
    inline uint32_t burst_pd  = Default::BURST_PD;
    inline uint32_t stim_pd   = Default::STIM_PD;
    inline float    burst_dc  = Default::BURST_DC;
    inline float    stim_dc   = Default::STIM_DC;
    inline float    frequency = Default::FREQUENCY;
    inline DCSequence dc_seq{std::begin(Default::DC_SEQ_VALS), std::end(Default::DC_SEQ_VALS)};

    // Update helpers
    inline uint16_t stagedUpdate = MutSetUUID::NONE;
    void updateFromBytes(uint16_t updateKey, const uint8_t* dataBytes, size_t dataLen);
    
    // Retrieval helpers
    constexpr SettingPtr getSettingPtr(uint16_t uuid) {
        using etl::as_const;
        switch (uuid) {
            case MutSetUUID::VOLTAGE:           return &as_const(voltage);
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
