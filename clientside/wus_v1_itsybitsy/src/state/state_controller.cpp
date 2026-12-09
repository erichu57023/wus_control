#include "state/state_controller.hpp"
#include "hw_manager.hpp"
#include "ble_manager.hpp"

// Setup initial state
RUNS_ONCE void StateController :: initialize(void) {
    Hardware::initialize();
    BLEManager::initialize();
    this->currentState->onEnter(this); // Enter the initial state
}

// Transition to a new state, calling the exit method of the current state and the enter method of the new state
void StateController :: changeState(StateName newStateName) {
    this->currentState->onExit(this);
    switch (newStateName) {
        using enum StateName;
        case BURSTING:
            this->currentState = &(this->burst);
            break;
        case IDLE:
            this->currentState = &(this->idle);
            break;
        case PROGRAMMING:
            this->currentState = &(this->program);
            break;
        case ADVERTISING:
            this->currentState = &(this->advert);
            break;
    }
    this->currentState->onEnter(this);
}

// Return the name of the current state
StateName StateController :: getState(void) {
    return this->currentState->getName();
}

// Call the update method of the current state
void StateController :: update(void) {
    this->currentState->update(this);
}

// Called on a connection event
void StateController :: onConnect(void) {
    this->changeState(StateName::IDLE); // Go to idle state
}

// Called on a disconnection event
void StateController :: onDisconnect(void) {
    this->changeState(StateName::ADVERTISING); // Go to advertising state
}

// Called on a BLE receive event
void StateController :: onSettingReceived(MutSetUUID::Type key, const uint8_t* data, uint16_t len) {
    // Enable or disable bursting
    if (key == MutSetUUID::ENABLE) {
        if (data[0]) {
            this->changeState(StateName::BURSTING);
        } else {
            this->changeState(StateName::IDLE);
        }

    // Stage update and transition to programming
    } else {
        Settings::updateFromBytes(key, data, len);
        Settings::stagedUpdate = key;
        this->changeState(StateName::PROGRAMMING);
    }
};