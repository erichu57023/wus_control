#pragma once
#include "state/state.hpp"

// Forward declarations
class StateController;
enum class StateName : uint8_t;

class AdvertisingState: public State {
public:
    // Default constructor/destructor
    AdvertisingState() = default;
    ~AdvertisingState() = default;
    AdvertisingState(const AdvertisingState&)               = delete; // copy construction
    AdvertisingState& operator=(const AdvertisingState&)    = delete; // copy assignment
    AdvertisingState(AdvertisingState&&)                    = delete; // move construction
    AdvertisingState& operator=(AdvertisingState&&)         = delete; // move assignment
    
    // Methods
    StateName getName(void) override;
    void onEnter(StateController* ctrl) override;
    void onExit(StateController* ctrl) override;
    void update(StateController* ctrl) override;
};
