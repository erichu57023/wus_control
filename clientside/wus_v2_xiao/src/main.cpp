#include <Arduino.h>
#include <Adafruit_TinyUSB.h> 
#include "state_controller.hpp"

// See "include/config.hpp" for a list of valid settings

void setup() {
    // Serial.begin(115200);
    // while (!Serial) {
    //     delay(100);
    // }
    StateController::initialize();
}

void loop() {
    StateController::update();
}