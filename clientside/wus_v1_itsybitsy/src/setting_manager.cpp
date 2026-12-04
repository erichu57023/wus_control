#include "setting_manager.h"
#include <iterator>

// Initialize settings with DEFAULT_SETTINGS.h
uint8_t  SettingManager :: pulse_count = PULSE_COUNT;
float    SettingManager :: frequency   = FREQUENCY;
uint32_t SettingManager :: timeout     = TIMEOUT;
uint32_t SettingManager :: burst_pd    = BURST_PD;
uint32_t SettingManager :: stim_pd     = STIM_PD;
float    SettingManager :: burst_dc    = BURST_DC;
float    SettingManager :: stim_dc     = STIM_DC;
DCSequence SettingManager :: dc_seq(std::begin(DC_SEQ_VALS), std::end(DC_SEQ_VALS));

SettingUpdate SettingManager :: updateQueue;
