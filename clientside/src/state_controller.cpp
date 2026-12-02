#include "state_controller.h"
#include "state.h"
#include "bursting_state.h"
#include "idle_state.h"
#include "programming_state.h"
#include "advertising_state.h"

StateController :: StateController() {
    BurstingState burstLcl(*this);
    IdleState idleLcl(*this);
    ProgrammingState programLcl(*this);
    AdvertisingState advertLcl(*this);

    this->burst = &burstLcl;
    this->idle = &idleLcl;
    this->program = &programLcl;
    this->advert = &advertLcl;

    this->setup_rgbLED();
}

// Transition to a new state, calling the exit method of the current state and the enter method of the new state
void StateController :: changeState(stateName newStateName) {
    if (this->currentState != nullptr) {
        this->currentState->onExit(*this);
    }

    State* newState = nullptr;
    switch (newStateName) {
        case BURSTING_STATE:
            newState = this->burst;
            break;
        case IDLE_STATE:
            newState = this->idle;
            break;
        case PROGRAMMING_STATE:
            newState = this->program;
            break;
        case ADVERTISING_STATE:
            newState = this->advert;
            break;
        case NULL_STATE:
            break;
    }
    this->currentState = newState;
    this->currentState->onEnter(*this);
}

// Return a pointer to the requested state
State* StateController :: getStatePtr(stateName state) {
    switch (state) {
        case BURSTING_STATE:
            return this->burst;
        case IDLE_STATE:
            return this->idle;
        case PROGRAMMING_STATE:
            return this->program;
        case ADVERTISING_STATE:
            return this->advert;
        case NULL_STATE:
            return nullptr;
    }
}

// Return the name of the current state
stateName StateController :: getCurrentState(void) {
    return this->currentState->getName();
}

// Call the update method of the current state
void StateController :: update(void) {
    this->currentState->update(*this);
}

// Set the DotStar RGB LED to the specified color
void StateController :: set_rgbLED(uint8_t rVal, uint8_t gVal, uint8_t bVal) {
    this->strip->setPixelColor(0, rVal, gVal, bVal);
    this->strip->show();
}

// Check if Bluetooth is currently connected
bool StateController :: is_connected(void) {
    return this->bf.connected(this->connection);
}

// Write to the Bursting Enabled characteristic to indicate whether bursting is currently on or off
void StateController :: report_bursting(bool burstOn) {
    this->reportEnabled.write8(burstOn);
}

// Initialize the DotStar RGB LED
void StateController :: setup_rgbLED(void) {
    this->strip = new Adafruit_DotStar(1, 8, 6, DOTSTAR_BGR);
    this->strip->begin();
    this->strip->setBrightness(1);
    this->strip->show();
}