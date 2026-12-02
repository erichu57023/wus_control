#pragma once

#include <Adafruit_DotStar.h>
#include <SPI.h>
#include <bluefruit.h>
#include "AD9833.h"
#include "TUSS4470.h"
#include "setting_manager.h"
#include "DEFAULT_SETTINGS.h"

enum stateName : uint8_t {NULL_STATE, ADVERTISING_STATE, BURSTING_STATE, IDLE_STATE, PROGRAMMING_STATE};
enum deviceStatus {DEVICE_OK, DEVICE_NO_CONNECT, DEVICE_INTERRUPT};

// Forward declarations
class State;
class BurstingState;
class IdleState;
class ProgrammingState;
class AdvertisingState;

class StateController {
public:
    // Singleton constructor/destructor
    static StateController& getInstance(void) {
        static StateController singleton;
        return singleton;
    }
    StateController(const StateController&)               = delete; // copy construction
    StateController& operator=(const StateController&)    = delete; // copy assignment
    StateController(StateController&&)                    = delete; // move construction
    StateController& operator=(StateController&&)         = delete; // move assignment

    // Instance variables
    AdafruitBluefruit& bf = Bluefruit;
    volatile uint16_t connection;
    SettingManager* settings;
    BLECharacteristic reportEnabled;
    AD9833* waveGen;
    TUSS4470* burstGen;
    volatile deviceStatus devStatus = DEVICE_NO_CONNECT;

    // Methods
    void changeState(stateName newStateName);
    State* getStatePtr(stateName state);
    stateName getCurrentState(void);
    void update(void);
    void set_rgbLED(uint8_t rVal, uint8_t gVal, uint8_t bVal);
    bool is_connected(void);
    void report_bursting(bool burstOn);
    
private:
    // Constructor
    StateController(void);

    // Instance variables
    State* currentState = nullptr;
    BurstingState* burst;
    IdleState* idle;
    ProgrammingState* program;
    AdvertisingState* advert;
    Adafruit_DotStar* strip;

    // Methods
    void setup_rgbLED(void);
};
