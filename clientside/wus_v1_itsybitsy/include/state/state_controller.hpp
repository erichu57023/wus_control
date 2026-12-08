#pragma once

#include "config.hpp"
#include "state/advertising.hpp"
#include "state/programming.hpp"
#include "state/idle.hpp"
#include "state/bursting.hpp"
#include <etl/singleton_base.h>

enum class StateName : uint8_t {ADVERTISING, PROGRAMMING, BURSTING, IDLE};

class StateController : public etl::singleton_base<StateController> {
public:
    StateController() : etl::singleton_base<StateController>(*this) {};

    void initialize(void);
    void update(void);
    void changeState(StateName newStateName);
    StateName getState(void);

    void onConnect(void);
    void onDisconnect(void);
    void onSettingReceived(MutSetUUID::Type key, const uint8_t* data, uint16_t len);

private:
    AdvertisingState advert{};
    ProgrammingState program{};
    BurstingState burst{};
    IdleState idle{};
    State* currentState = &advert;
};
