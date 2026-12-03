#pragma once

#include "state.h"

// Forward declarations
class StateController;
enum stateName : uint8_t;

class IdleState: public State {
public:
    // Default constructor/destructor
    IdleState() = default;
    ~IdleState() = default;
    IdleState(const IdleState&)               = delete; // copy construction
    IdleState& operator=(const IdleState&)    = delete; // copy assignment
    IdleState(IdleState&&)                    = delete; // move construction
    IdleState& operator=(IdleState&&)         = delete; // move assignment

    // Methods
    stateName getName(void);
    void onEnter(StateController* ctrl);
    void onExit(StateController* ctrl);
    void update(StateController* ctrl);
};
