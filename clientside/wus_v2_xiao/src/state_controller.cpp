#include "state_controller.hpp"
#include "hw_manager.hpp"
#include "ble_manager.hpp"

// Setup initial state
RUNS_ONCE void StateController :: initialize() {
    Hardware::initialize();
    BLEManager::initialize();
    currentStateEnter(); // Enter the initial state
}

// Transition to a new state, calling the exit method of the current state and the enter method of the new state
void StateController :: changeState(StateName newStateName) {
    currentStateExit();
    currentState = newStateName;
    currentStateEnter();
}

// Return the name of the current state
StateName StateController :: getState() {
    return currentState;
}

// Called on a connection event
void StateController :: onConnect() {
    changeState(StateName::IDLE); // Go to idle state
}

// Called on a disconnection event
void StateController :: onDisconnect() {
    changeState(StateName::ADVERTISING); // Go to advertising state
}

// Called on a BLE receive event
void StateController :: onSettingReceived(SettingUUID::Type key, const uint8_t* data, uint16_t len) {
    // Enable or disable bursting
    if (key == SettingUUID::ENABLE) {
        if (data[0]) {
            changeState(StateName::BURSTING);
        } else {
            changeState(StateName::IDLE);
        }

    // Stage update and transition to programming
    } else {
        Settings::updateFromBytes(key, data, len);
        Settings::stagedUpdate = key;
        changeState(StateName::PROGRAMMING);
    }
};


// Call onEnter() for the current state
void StateController :: currentStateEnter() {
    switch (currentState) {
        using enum StateName;
        case ADVERTISING:
            AdvertisingState::onEnter(); break;
        case PROGRAMMING:
            ProgrammingState::onEnter(); break;
        case BURSTING:
            BurstingState::onEnter(); break;
        case IDLE:
            IdleState::onEnter(); break;
    }
}

// Call onExit() for the current state
void StateController :: currentStateExit() {
    switch (currentState) {
        using enum StateName;
        case ADVERTISING:
            AdvertisingState::onExit(); break;
        case PROGRAMMING:
            ProgrammingState::onExit(); break;
        case BURSTING:
            BurstingState::onExit(); break;
        case IDLE:
            IdleState::onExit(); break;
    }
}

// Call update() for the current state
void StateController :: update() {
    switch (currentState) {
        using enum StateName;
        case ADVERTISING:
            AdvertisingState::update(); break;
        case PROGRAMMING:
            ProgrammingState::update(); break;
        case BURSTING:
            BurstingState::update(); break;
        case IDLE:
            IdleState::update(); break;
    }
}
