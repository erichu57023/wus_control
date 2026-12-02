#include <Arduino.h>
#include "state_controller.h"
#include <hal/nrf_power.h>

// See "DEFAULT_SETTINGS.h" for a list of valid settings

StateController& ctrl = StateController::getInstance();

void setup() {
    // Serial.begin(115200);
    nrf_power_dcdcen_set(NRF_POWER, true);
    ctrl.changeState(PROGRAMMING_STATE);
}

void loop() {
    ctrl.update();
}
