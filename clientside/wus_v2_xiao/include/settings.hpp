#pragma once

#include "config.hpp"
#include <iterator>
#include <etl/vector.h>
#include <etl/variant.h>
#include <etl/utility.h>

using DCSequence = etl::vector<uint8_t, MAX_SEQ_LEN>;
using SettingType = etl::variant<etl::monostate, bool, uint32_t, float, etl::ivector<uint8_t>*>;

// Global settings store
namespace Settings {
    // Mutable instance variables
    inline bool     enabled   = false;
    inline float    voltage   = Default::VOLTAGE;
    inline uint32_t timeout   = Default::TIMEOUT;
    inline uint32_t burst_pd  = Default::BURST_PD;
    inline uint32_t stim_pd   = Default::STIM_PD;
    inline float    burst_dc  = Default::BURST_DC;
    inline float    stim_dc   = Default::STIM_DC;
    inline float    frequency = Default::FREQUENCY;
    inline DCSequence dc_seq{std::begin(Default::DC_SEQ_VALS), std::end(Default::DC_SEQ_VALS)};

    // Update helpers
    inline uint16_t stagedUpdate = SettingUUID::NONE;
    inline void updateFromBytes(uint16_t updateKey, const uint8_t* dataBytes, size_t dataLen) {
        switch (updateKey) {
            using namespace SettingUUID;
            case VOLTAGE:   memcpy(&voltage,   dataBytes, dataLen);        break;
            case FREQUENCY: memcpy(&frequency, dataBytes, dataLen);        break;
            case TIMEOUT:   memcpy(&timeout,   dataBytes, dataLen);        break;
            case BURST_PD:  memcpy(&burst_pd,  dataBytes, dataLen);        break;
            case BURST_DC:  memcpy(&burst_dc,  dataBytes, dataLen);        break;
            case STIM_PD:   memcpy(&stim_pd,   dataBytes, dataLen);        break;
            case STIM_DC:   memcpy(&stim_dc,   dataBytes, dataLen);        break;
            case DC_SEQ:    dc_seq.assign(dataBytes, dataBytes + dataLen); break;
            default: break;
        }
    };
        
    // Retrieval helper
    inline SettingType getValueOf(uint16_t uuid) {
        switch (uuid) {
            using namespace SettingUUID;
            case ENABLE:    return enabled;
            case VOLTAGE:   return voltage;
            case FREQUENCY: return frequency;
            case TIMEOUT:   return timeout;
            case BURST_PD:  return burst_pd;
            case BURST_DC:  return burst_dc;
            case STIM_PD:   return stim_pd;
            case STIM_DC:   return stim_dc;
            case DC_SEQ:    return static_cast<etl::ivector<uint8_t>*>(&dc_seq);
            default:        return etl::monostate{};
        }
    };
};
