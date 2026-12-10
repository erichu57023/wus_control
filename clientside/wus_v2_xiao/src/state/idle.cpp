#include "state/idle.hpp"
#include "state/state_controller.hpp"
#include "hw_manager.hpp"

StateName IdleState :: getName(void) { return StateName::IDLE; }

void IdleState :: onEnter(StateController* /*ctrl*/) {
    Hardware::setRGBLED(false, true, false); // green
}

void IdleState :: onExit(StateController* /*ctrl*/) {}

void IdleState :: update(StateController* /*ctrl*/) {
    yield();
}
