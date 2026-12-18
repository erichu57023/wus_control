#pragma once

#include "config.hpp"
#include <concepts>

enum class StateName : uint8_t {ADVERTISING, PROGRAMMING, IDLE, BURSTING};

// Static state controller class
class StateController {
public:
    // Prevent instantiation
    StateController() = delete;

    static void initialize();
    static void update();
    static void changeState(StateName newStateName);
    static StateName getState();

    static void onConnect();
    static void onDisconnect();
    static void onSettingReceived(SettingUUID::Type key, const uint8_t* data, uint16_t len);

private:
    static inline StateName currentState{StateName::ADVERTISING};
    static void currentStateEnter();
    static void currentStateExit();
};


// Static State interface
template <typename T>
concept State = requires() {
    { T::getName() } -> std::same_as<StateName>;
    { T::onEnter() } -> std::same_as<void>;
    { T::onExit()  } -> std::same_as<void>;
    { T::update()  } -> std::same_as<void>;
};

// Static State class definitions
class AdvertisingState {
public:
    AdvertisingState() = delete;
    static StateName getName();
    static void onEnter();
    static void onExit();
    static void update();
};
class ProgrammingState {
public:
    ProgrammingState() = delete;
    static StateName getName();
    static void onEnter();
    static void onExit();
    static void update();
};
class IdleState {
public:
    IdleState() = delete;
    static StateName getName();
    static void onEnter();
    static void onExit();
    static void update();
};
class BurstingState {
public:
    BurstingState() = delete;
    static StateName getName();
    static void onEnter();
    static void onExit();
    static void update();
};

// Compile-time check that static states follow interface
static_assert(State<AdvertisingState>);
static_assert(State<ProgrammingState>);
static_assert(State<IdleState>);
static_assert(State<BurstingState>);