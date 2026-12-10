#pragma once
#include "state/state.hpp"

// Forward declarations
class StateController;
enum class StateName : uint8_t;

class BurstingState: public State {
public:
    // Default constructor/destructor
    BurstingState() = default;
    ~BurstingState() = default;
    BurstingState(const BurstingState&)               = delete; // copy construction
    BurstingState& operator=(const BurstingState&)    = delete; // copy assignment
    BurstingState(BurstingState&&)                    = delete; // move construction
    BurstingState& operator=(BurstingState&&)         = delete; // move assignment

    // Methods
    StateName getName(void) override;
    void onEnter(StateController* ctrl) override;
    void onExit(StateController* ctrl) override;
    void update(StateController* ctrl) override;
};