#include "state_controller.hpp"
#include "hw_manager.hpp"

StateName IdleState :: getName() { 
    return StateName::IDLE; 
}

void IdleState :: onEnter() {
    Hardware::setRGBLED(false, true, false); // green
}

void IdleState :: onExit() {}

void IdleState :: update() {
    yield();
}
