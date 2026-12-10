#include "state/bursting.hpp"
#include "state/state_controller.hpp"
#include "hw_manager.hpp"
#include "ble_manager.hpp"

StateName BurstingState :: getName(void) { return StateName::BURSTING; }

void BurstingState :: onEnter(StateController* /*ctrl*/) {
    Hardware::setRGBLED(true, true, true); // white
    Hardware::sonicOn();
    BLEManager::writeBurstState(true);
}

// Turn off stimulation and put burst generator in standby mode
void BurstingState :: onExit(StateController* /*ctrl*/) {
    Hardware::sonicOff();
    BLEManager::writeBurstState(false);
}

// Remain in bursting state until an interrupt triggers exit
void BurstingState :: update(StateController* /*ctrl*/) { 
    yield();
}

