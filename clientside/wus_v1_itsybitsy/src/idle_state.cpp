#include "idle_state.h"
#include "state_controller.h"

stateName IdleState :: getName(void) {
    return IDLE_STATE;
}

void IdleState :: onEnter(StateController* ctrl) {
    ctrl->set_rgbLED(0, 255, 0); // green
}

void IdleState :: onExit(StateController* ctrl) {}

void IdleState :: update(StateController* ctrl) {
    yield();
}
