#include "state/advertising.hpp"
#include "state/state_controller.hpp"
#include "hw_manager.hpp"
#include "ble_manager.hpp"

StateName AdvertisingState :: getName(void) { return StateName::ADVERTISING; }

void AdvertisingState :: onEnter(StateController* /*ctrl*/) {
    Hardware::setRGBLED(true, false, false); // red
    BLEManager::startAdvertisement();
}

void AdvertisingState :: onExit(StateController* /*ctrl*/) {
    BLEManager::stopAdvertisement();
}

void AdvertisingState :: update(StateController* /*ctrl*/) {
    yield();
}
