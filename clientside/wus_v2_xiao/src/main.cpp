#include <Arduino.h>
#include <Adafruit_TinyUSB.h> 
#include "state_controller.hpp"

// See "include/config.hpp" for a list of valid settings

void setup() {
    StateController::initialize();
}

void loop() {
    StateController::update();
}