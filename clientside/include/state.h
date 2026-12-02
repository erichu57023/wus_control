#pragma once

#include "state_controller.h"

// Forward declarations
enum stateName : uint8_t;
class StateController;

// State interface
class State {
public:
    // Inherited constructor/destructor
    State(StateController& ctrl) : parent(&ctrl) {};
    virtual ~State() = default;
    State(const State&)               = delete; // copy construction
    State& operator=(const State&)    = delete; // copy assignment
    State(State&&)                    = delete; // move construction
    State& operator=(State&&)         = delete; // move assignment

    virtual stateName getName(void) = 0;
    virtual void onEnter(StateController& ctrl) = 0;
    virtual void onExit(StateController& ctrl) = 0;
    virtual void update(StateController& ctrl) = 0;
    void yield(void) {
        delay(1000); // Calls vTaskDelay in FreeRTOS to sleep the CPU; can be interrupted
    }
    
private:
    StateController* parent;
};


