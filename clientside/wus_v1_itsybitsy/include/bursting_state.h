#pragma once

#include "state.h"
#include "setting_manager.h"
#include <nrfx_pwm.h>
extern "C" {
    #include <hal/nrf_timer.h>
    // #include <hal/nrf_gpiote.h>
    #include <hal/nrf_ppi.h>
}

// Forward declarations
class StateController;
enum stateName : uint8_t;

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
    stateName getName(void);
    void onEnter(StateController* ctrl);
    void onExit(StateController* ctrl);
    void update(StateController* ctrl);
    
    static void pulseOn(void);
    static void pulseOff(void);

    static void initialize(void);
    static void program_PWM(void);
    static void program_stim_timer(void);
    static void program_timeout_timer(void);
    static void program_event_hooks(void);

private:
    // Instance variables
    static nrf_timer_cc_channel_t stimOffClock, stimOnClock, timeoutClock;
    static uint16_t compareSeq[256];
    static nrf_ppi_channel_t onHook, offHook;
    static constexpr bool centeredPWM = 0;
    static constexpr uint32_t burstPin = itsybitsy_pin_to_gpio[SettingManager::cs_burst_control];

    // Methods
    static void program_simple_PWM();
    static void program_arbitrary_PWM();

};

extern "C" {
    void TIMER2_IRQHandler(void);
}
