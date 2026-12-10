#include "settings.hpp"

void Settings :: updateFromBytes (uint16_t updateKey, const uint8_t* dataBytes, size_t dataLen) {
    switch (updateKey) {
        using namespace MutSetUUID;
        case VOLTAGE:   // For safety, output voltage must be clamped
            memcpy(&voltage,   dataBytes, dataLen);        
            break;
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
