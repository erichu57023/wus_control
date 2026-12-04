#pragma once

#include <Adafruit_DotStar.h>
#include <bluefruit.h>
#include "AD9833.h"
#include "TUSS4470.h"
#include "setting_manager.h"
#include "DEFAULT_SETTINGS.h"
#include "bursting_state.h"
#include "idle_state.h"
#include "programming_state.h"
#include "advertising_state.h"

enum stateName : uint8_t {NULL_STATE, ADVERTISING_STATE, BURSTING_STATE, IDLE_STATE, PROGRAMMING_STATE};
enum deviceStatus {DEVICE_OK, DEVICE_NO_CONNECT, DEVICE_INTERRUPT};

// Forward declarations
class State;

class StateController {
public:
    // Default constructor/destructor
    StateController();
    ~StateController();
    StateController(const StateController&)               = delete; // copy construction
    StateController& operator=(const StateController&)    = delete; // copy assignment
    StateController(StateController&&)                    = delete; // move construction
    StateController& operator=(StateController&&)         = delete; // move assignment

    // Owned instances
    SettingManager settings;
    BLECharacteristic enableChar{ENABLE_UUID, RD_WTNR_NOTIFY, 1, true};
    uint16_t connection = 0;
    deviceStatus devStatus = DEVICE_NO_CONNECT;

    // Non-owning pointers
    AdafruitBluefruit& bf = Bluefruit;
    AD9833 waveGen;
    TUSS4470 burstGen;

    // Methods
    void initialize(void);
    void update(void);
    void changeState(stateName newStateName);
    State* getStatePtr(stateName state);
    stateName getCurrentState(void);
    void set_rgbLED(uint8_t rVal, uint8_t gVal, uint8_t bVal);
    bool is_connected(void);
    void report_bursting(bool burstOn);

    // Static self-reference
    static StateController* getInstance(void);
    
private:
    // Owned instances
    BurstingState burst;
    IdleState idle;
    ProgrammingState program;
    AdvertisingState advert;
    Adafruit_DotStar strip;

    // Non-owning pointers
    State* currentState = nullptr;

    // Static self-reference
    static StateController* self;
};
