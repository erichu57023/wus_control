#include "setting_manager.h"

uint8_t  SettingManager :: voltage     = VOLTAGE;
uint8_t  SettingManager :: pulse_count = PULSE_COUNT;
float    SettingManager :: frequency   = FREQUENCY;
uint32_t SettingManager :: timeout     = TIMEOUT;
uint32_t SettingManager :: burst_pd    = BURST_PD;
uint32_t SettingManager :: stim_pd     = STIM_PD;
float    SettingManager :: burst_dc    = BURST_DC;
float    SettingManager :: stim_dc     = STIM_DC;
DCSequence SettingManager :: dc_seq;
SettingUpdate SettingManager :: updateQueue;

SettingManager :: SettingManager(void) {
    // Must copy data over dynamically
    dc_seq.length = arraysize(DC_SEQ_VALS);
    dc_seq.arrayPtr = const_cast<uint8_t*>(DC_SEQ_VALS);
}
