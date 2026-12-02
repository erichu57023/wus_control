#include <Arduino.h>
#include "state_controller.h"
#include <hal/nrf_power.h>

// See "DEFAULT_SETTINGS.h" for a list of valid settings

StateController* device = &StateController::getInstance();

void setup() {
    // Serial.begin(115200);
    nrf_power_dcdcen_set(NRF_POWER, true);
    device->go_to_state(PROGRAMMING_STATE);
}

void loop() {
    device->update();
}
