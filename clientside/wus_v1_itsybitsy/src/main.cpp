#include <Arduino.h>
#include "state_controller.h"


// See "DEFAULT_SETTINGS.h" for a list of valid settings

StateController ctrl;

void setup() {
    ctrl.initialize();
    ctrl.changeState(PROGRAMMING_STATE);
}

void loop() {
    ctrl.update();
}