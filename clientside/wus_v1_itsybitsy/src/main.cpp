#include <Arduino.h>
#include "state/state_controller.hpp"

// See "config.hpp" for a list of valid settings

StateController ctrl;

void setup() {
    ctrl.initialize();
}

void loop() {
    ctrl.update();
}