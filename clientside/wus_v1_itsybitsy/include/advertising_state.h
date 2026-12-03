#pragma once

#include "state.h"
#include <bluefruit.h>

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
    BLEService constSetServ;
    BLECharacteristic csTUSS4470Set, csAD9833Set, csBurstCTRLSet, regModeSet,
                        preDriverModeSet, currentModeSet, ioModeSet;
    
    BLEService mutSetServ;
    BLECharacteristic voltageSet, pulseCountSet, frequencySet, timeoutSet, 
                        burstPDSet, stimPDSet, burstDCSet, stimDCSet, dcSeqSet;

    // Methods
    void initialize(StateController* ctrl);
    void advertise(StateController* ctrl);
};

void connect_callback(uint16_t conn_handle);
void disconnect_callback(uint16_t conn_handle, uint8_t reason);
void setting_rx_callback(uint16_t conn_hdl, BLECharacteristic* chr, uint8_t* data, uint16_t len);
