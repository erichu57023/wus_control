#include "state/idle.hpp"
#include "state/state_controller.hpp"
#include "hw_manager.hpp"

StateName IdleState :: getName(void) { return StateName::IDLE; }

void IdleState :: onEnter(StateController* /*ctrl*/) {
    Hardware::setRGBLED(0, 255, 0); // green
}

void IdleState :: onExit(StateController* /*ctrl*/) {}

void IdleState :: update(StateController* /*ctrl*/) {
    yield();
}
