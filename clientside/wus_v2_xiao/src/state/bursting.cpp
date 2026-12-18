#include "state_controller.hpp"
#include "hw_manager.hpp"
#include "ble_manager.hpp"

StateName BurstingState :: getName() { 
    return StateName::BURSTING; 
}

void BurstingState :: onEnter() {
    Hardware::setRGBLED(false, false, true); // blue
    Hardware::sonicOn();
    BLEManager::writeBurstState(true);
}

// Turn off stimulation and put burst generator in standby mode
void BurstingState :: onExit() {
    Hardware::sonicOff();
    BLEManager::writeBurstState(false);
}

// Remain in bursting state until an interrupt triggers exit
void BurstingState :: update() { 
    yield();
}

