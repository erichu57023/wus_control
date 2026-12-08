#include "state/programming.hpp"
#include "state/state_controller.hpp"
#include "hw_manager.hpp"

// Return state name
StateName ProgrammingState :: getName(void) { return StateName::PROGRAMMING; }

// Initialize all settings if starting up, otherwise change a particular setting as reported by AdvertisingState
void ProgrammingState :: onEnter(StateController* /*ctrl*/) {
    Hardware::setRGBLED(255, 255, 0); // yellow
    switch (Settings::stagedUpdate) { 
        using namespace MutSetUUID;
        case NONE: 
        case TIMEOUT:
            break;
        case PULSE_CT:
            Hardware::programPulseCount();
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

void ProgrammingState :: onExit(StateController* /*ctrl*/) {}

void ProgrammingState :: update(StateController* ctrl) {    
    ctrl->changeState(StateName::IDLE);
}
