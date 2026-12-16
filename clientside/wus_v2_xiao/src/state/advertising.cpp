#include "state_controller.hpp"
#include "hw_manager.hpp"
#include "ble_manager.hpp"

StateName AdvertisingState :: getName() { 
    return StateName::ADVERTISING; 
}

void AdvertisingState :: onEnter() {
    Hardware::setRGBLED(true, false, false); // red
    BLEManager::startAdvertisement();
}

void AdvertisingState :: onExit() {
    BLEManager::stopAdvertisement();
}

void AdvertisingState :: update() {
    yield();
}
