#pragma once

#include "state.h"

// Forward declarations
class StateController;
enum stateName : uint8_t;

class ProgrammingState: public State {
public:
    // Default constructor/destructor
    ProgrammingState(StateController& ctrl) : State(ctrl) {};
    ~ProgrammingState() = default;
    ProgrammingState(const ProgrammingState&)               = delete; // copy construction
    ProgrammingState& operator=(const ProgrammingState&)    = delete; // copy assignment
    ProgrammingState(ProgrammingState&&)                    = delete; // move construction
    ProgrammingState& operator=(ProgrammingState&&)         = delete; // move assignment

    // Methods
    stateName getName(void);
    void onEnter(StateController& ctrl);
    void onExit(StateController& ctrl);
    void update(StateController& ctrl);

private:
    // Instance variables
    bool initialized = false;

    // Methods
    void startup_sequence(StateController& ctrl);
    void change_setting(StateController& ctrl);
};
