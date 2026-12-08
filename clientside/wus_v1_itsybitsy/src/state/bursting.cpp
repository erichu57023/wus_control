#include "state/bursting.hpp"
#include "state/state_controller.hpp"
#include "hw_manager.hpp"
#include "ble_manager.hpp"

StateName BurstingState :: getName(void) { return StateName::BURSTING; }

void BurstingState :: onEnter(StateController* /*ctrl*/) {
    Hardware::setRGBLED(0, 0, 255); // blue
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

