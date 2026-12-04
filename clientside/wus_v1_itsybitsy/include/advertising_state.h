#pragma once

#include "state.h"
#include <bluefruit.h>
#include "DEFAULT_SETTINGS.h"

#define RD_WTNR_NOTIFY 0b00010110

// Forward declarations
class StateController;
enum stateName : uint8_t;

class AdvertisingState: public State {
public:
    // Default constructor/destructor
    AdvertisingState() = default;
    ~AdvertisingState() = default;
    AdvertisingState(const AdvertisingState&)               = delete; // copy construction
    AdvertisingState& operator=(const AdvertisingState&)    = delete; // copy assignment
    AdvertisingState(AdvertisingState&&)                    = delete; // move construction
    AdvertisingState& operator=(AdvertisingState&&)         = delete; // move assignment
    
    // Methods
    stateName getName(void);
    void onEnter(StateController* ctrl);
    void onExit(StateController* ctrl);
    void update(StateController* ctrl);

private:
    // Instance variables
    bool initialized = false;
    BLEDis bledis;
    BLEService constSetServ{CONST_SETTING_SRV_UUID};
    BLECharacteristic csTUSS4470Char    {TUSS4470_UUID,         CHR_PROPS_READ, 1, true}, 
                      csAD9833Char      {AD9833_UUID,           CHR_PROPS_READ, 1, true},
                      csBurstCTRLChar   {BURST_CTRL_UUID,       CHR_PROPS_READ, 1, true},
                      regModeChar       {REGULATED_MODE_UUID,   CHR_PROPS_READ, 1, true},
                      preDriverModeChar {PRE_DRIVER_MODE_UUID,  CHR_PROPS_READ, 1, true}, 
                      currentModeChar   {CURRENT_MODE_UUID,     CHR_PROPS_READ, 1, true},
                      ioModeChar        {IO_MODE_UUID,          CHR_PROPS_READ, 1, true},
                      voltageChar       {VOLTAGE_UUID,          CHR_PROPS_READ, 1, true};

    BLEService mutSetServ{MUT_SETTING_SRV_UUID};
    BLECharacteristic pulseCountChar    {PULSE_CT_UUID,     RD_WTNR_NOTIFY, 1, true},
                      frequencyChar     {FREQUENCY_UUID,    RD_WTNR_NOTIFY, 4, true},
                      timeoutChar       {TIMEOUT_UUID,      RD_WTNR_NOTIFY, 4, true},
                      burstPDChar       {BURST_PD_UUID,     RD_WTNR_NOTIFY, 4, true},
                      stimPDChar        {STIM_PD_UUID,      RD_WTNR_NOTIFY, 4, true},
                      burstDCChar       {BURST_DC_UUID,     RD_WTNR_NOTIFY, 4, true},
                      stimDCChar        {STIM_DC_UUID,      RD_WTNR_NOTIFY, 4, true},
                      dcSeqChar         {DCSEQ_UUID,        RD_WTNR_NOTIFY, 256, false};

    // Methods
    void initialize(StateController* ctrl);
    void advertise(StateController* ctrl);
};

void connect_callback(uint16_t conn_handle);
void disconnect_callback(uint16_t conn_handle, uint8_t reason);
void setting_rx_callback(uint16_t conn_hdl, BLECharacteristic* chr, uint8_t* data, uint16_t len);
