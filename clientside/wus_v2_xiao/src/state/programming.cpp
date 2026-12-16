#include "state_controller.hpp"
#include "hw_manager.hpp"

// Return state name
StateName ProgrammingState :: getName() { 
    return StateName::PROGRAMMING; 
}

// Initialize all settings if starting up, otherwise change a particular setting as reported by AdvertisingState
void ProgrammingState :: onEnter() {
    Hardware::setRGBLED(true, true, false); // yellow
    switch (Settings::stagedUpdate) { 
        using namespace MutSetUUID;
        case NONE: 
        case TIMEOUT:
            break;
        case VOLTAGE:
            Hardware::programVoltage();
            break;
        case FREQUENCY:
            Hardware::programFrequency();
            break;
        case BURST_PD:
        case BURST_DC:
        case DC_SEQ:    
            Hardware::programPWM();
            break;
        case STIM_PD:
        case STIM_DC:
            Hardware::programStimTimer();
            break;
    }
    Settings::stagedUpdate = MutSetUUID::NONE;
}

void ProgrammingState :: onExit() {}

void ProgrammingState :: update() {    
    StateController::changeState(StateName::IDLE);
}
