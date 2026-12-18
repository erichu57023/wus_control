#include "state_controller.hpp"
#include "hw_manager.hpp"

// Return state name
StateName ProgrammingState :: getName() { 
    return StateName::PROGRAMMING; 
}

// Change a particular setting as staged by AdvertisingState
void ProgrammingState :: onEnter() {
    Hardware::setRGBLED(true, true, false); // yellow
    switch (Settings::stagedUpdate) { 
        using namespace SettingUUID;
        case NONE:
        case ENABLE:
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
    Settings::stagedUpdate = SettingUUID::NONE;
}

void ProgrammingState :: onExit() {}

void ProgrammingState :: update() {    
    StateController::changeState(StateName::IDLE);
}
