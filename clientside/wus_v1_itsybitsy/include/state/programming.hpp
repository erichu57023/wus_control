#pragma once
#include "state/state.hpp"

// Forward declarations
class StateController;
enum class StateName : uint8_t;

class ProgrammingState: public State {
public:
    // Default constructor/destructor
    ProgrammingState() = default;
    ~ProgrammingState() = default;
    ProgrammingState(const ProgrammingState&)               = delete; // copy construction
    ProgrammingState& operator=(const ProgrammingState&)    = delete; // copy assignment
    ProgrammingState(ProgrammingState&&)                    = delete; // move construction
    ProgrammingState& operator=(ProgrammingState&&)         = delete; // move assignment

    // Methods
    StateName getName(void) override;
    void onEnter(StateController* ctrl) override;
    void onExit(StateController* ctrl) override;
    void update(StateController* ctrl) override;
};
