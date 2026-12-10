#pragma once
#include <Arduino.h>

// Forward declarations
class StateController;
enum class StateName : uint8_t;

// State interface
class State {
public:
    // Inherited constructor/destructor
    State() = default;
    virtual ~State() = default;                 // Must be virtual
    State(const State&)               = delete; // copy construction
    State& operator=(const State&)    = delete; // copy assignment
    State(State&&)                    = delete; // move construction
    State& operator=(State&&)         = delete; // move assignment

    virtual StateName getName(void) = 0;
    virtual void onEnter(StateController* ctrl) = 0;
    virtual void onExit(StateController* ctrl) = 0;
    virtual void update(StateController* ctrl) = 0;
};


