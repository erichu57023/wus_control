#pragma once
#include "state/state.hpp"

// Forward declarations
class StateController;
enum class StateName : uint8_t;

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
    StateName getName(void) override;
    void onEnter(StateController* ctrl) override;
    void onExit(StateController* ctrl) override;
    void update(StateController* ctrl) override;
};
