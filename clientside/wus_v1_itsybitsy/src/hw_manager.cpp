#include "hw_manager.hpp"
#include "state/state_controller.hpp"
extern "C" {
    #include <nrf_power.h>
    #include <nrf_gpio.h>
    #include <nrf_pwm.h>
    #include <nrf_gpiote.h>
}

/* Initialize all settings only once */
void Hardware :: initialize(void) {
    if (_initialized) { return; }
    
    // Enable dc-dc converter for power efficiency
    nrf_power_dcdcen_set(NRF_POWER, true);

    // Set up LED GPIOTE (to turn ON immediately when GPIOTE is enabled)
    nrf_gpiote_task_configure(gpioteModule, ledTask, LED_PIN, NRF_GPIOTE_POLARITY_NONE, NRF_GPIOTE_INITIAL_VALUE_LOW);
    nrf_gpiote_task_enable(gpioteModule, ledTask);               // Enable LED auto-control

    // Set up burst pin for PWM output
    nrf_gpio_cfg_output(burstPin);      // Configure burst pin as output
    nrf_gpio_pin_set(burstPin);         // Default ON

    // Enable DotStar LED and turn off
    dotstar.begin();
    dotstar.setBrightness(1);
    setRGBLED(0, 0, 0);

    // Enable wave generator
    waveGen.Begin();
    waveGen.SleepMode(true);
    waveGen.ApplySignal(SQUARE_WAVE, REG0, Settings::frequency);

    // Enable burst generator
    burstGen.set(
        Settings::voltage, 
        static_cast<CurrentMode::Type>(Settings::current_mode), 
        static_cast<IOMode::Type>(Settings::io_mode), 
        Settings::pulse_count
    );
    if (Settings::regulated_mode) {burstGen.enableRegulation();}
    if (Settings::pre_driver_mode) {burstGen.enablePreDriver();}
    burstGen.enableStandbyMode();
    
    // Set up PWM for PRF + DC controL
    uint32_t output_pins[4] = {burstPin, NRF_PWM_PIN_NOT_CONNECTED, NRF_PWM_PIN_NOT_CONNECTED, NRF_PWM_PIN_NOT_CONNECTED};
    nrf_pwm_pins_set(pwmModule, output_pins);
    nrf_pwm_decoder_set(pwmModule, NRF_PWM_LOAD_COMMON, NRF_PWM_STEP_AUTO);    // Common if only 1 pin needed
    nrf_pwm_loop_set(pwmModule, 0xFFFF); // Loop as many times as possible
    nrf_pwm_shorts_enable(pwmModule, NRF_PWM_SHORT_LOOPSDONE_SEQSTART0_MASK);  // If somehow loops complete, restart
    programPWM();

    // Set up stim timers for pulse timing
    nrf_timer_mode_set(stimTimer, NRF_TIMER_MODE_TIMER);
    nrf_timer_bit_width_set(stimTimer, NRF_TIMER_BIT_WIDTH_32);
    nrf_timer_shorts_enable(stimTimer, NRF_TIMER_SHORT_COMPARE1_CLEAR_MASK);   // Clear on full stim period
    nrf_timer_int_disable(stimTimer, NRF_TIMER_INT_COMPARE0_MASK | NRF_TIMER_INT_COMPARE1_MASK); // Disable interrupts
    programStimTimer();

    // Set up timeout timer for automatic return to idle state after stimulation
    nrf_timer_mode_set(timeoutTimer, NRF_TIMER_MODE_TIMER);
    nrf_timer_bit_width_set(timeoutTimer, NRF_TIMER_BIT_WIDTH_32);
    nrf_timer_shorts_enable(timeoutTimer, NRF_TIMER_SHORT_COMPARE0_CLEAR_MASK); // Clear on timeout
    nrf_timer_int_enable(timeoutTimer, NRF_TIMER_INT_COMPARE0_MASK); // Enable timeout interrupt
    NVIC_SetPriority(TIMER2_IRQn, 5); // Set low priority to avoid interrupt conflicts
    NVIC_EnableIRQ(TIMER2_IRQn);
    programTimeoutTimer();

    // Set up PPI hooks for automatic triggering of events
    nrf_ppi_channel_and_fork_endpoint_setup(hookModule, onHook,                      
        nrf_timer_event_address_get(stimTimer, NRF_TIMER_EVENT_COMPARE1),    // When stim reaches full period
        nrf_pwm_task_address_get(pwmModule, NRF_PWM_TASK_SEQSTART0),         // Start PWM
        nrf_gpiote_set_task_get(ledTask)                                     // LED ON
    );
    nrf_ppi_channel_and_fork_endpoint_setup(hookModule, offHook, 
        nrf_timer_event_address_get(stimTimer, NRF_TIMER_EVENT_COMPARE0),    // When stim on-time is complete
        nrf_pwm_task_address_get(pwmModule, NRF_PWM_TASK_STOP),              // Stop PWM
        nrf_gpiote_clr_task_get(ledTask)                                     // LED OFF
    );
    nrf_ppi_channel_and_fork_endpoint_setup(hookModule, timeoutHook, 
        nrf_timer_event_address_get(timeoutTimer, NRF_TIMER_EVENT_COMPARE0), // When timeout is complete
        nrf_pwm_task_address_get(pwmModule, NRF_PWM_TASK_STOP),              // Stop PWM
        nrf_gpiote_clr_task_get(ledTask)                                     // LED OFF
    );
    
    // Enable hooks
    nrf_ppi_channel_enable(hookModule, onHook);
    nrf_ppi_channel_enable(hookModule, offHook);
    nrf_ppi_channel_enable(hookModule, timeoutHook);

    _initialized = false;
}


// Set up PWM based on whether a DC sequence is specified by the user
void Hardware :: programPWM(void) {
    if (Settings::dc_seq.size() <= 1) {
        programSimplePWM();    // DC sequence ignored
    } else {
        programArbitraryPWM(); // DC sequence used
    }
}


// Set up a constant duty cycle PWM output.
void Hardware :: programSimplePWM(void) {
    // Calculate PWM register values
    float countTop = 16.0f * Settings::burst_pd; // Start 
    uint8_t prescaler = 0;
    while (countTop > 0x7fff && prescaler < 7) { // countTop is a 15-bit register
        prescaler++;
        countTop /= 2;
    }
    countTop = round(countTop);
    uint16_t compVal = round(countTop * Settings::burst_dc / 100.0f);

    static nrf_pwm_values_common_t compValCommon = compVal | polarityMask; // NEEDS to be in a fixed memory location

    // Set PWM register values
    nrf_pwm_configure(pwmModule, static_cast<nrf_pwm_clk_t>(prescaler), 
                      NRF_PWM_MODE_UP, countTop);

    // Define a duty cycle sequence
    nrf_pwm_sequence_t seq0;
    seq0.length = 1;
    seq0.values.p_common = &compValCommon;
    seq0.end_delay = 0;
    seq0.repeats = 0;

    // Set both sequences to allow looping shortcut
    nrf_pwm_sequence_set(pwmModule, 0, &seq0);
    nrf_pwm_sequence_set(pwmModule, 1, &seq0);
}


/*  Set up an arbitrary duty cycle sequence playback for the pulse ON time, 
    with a delay for the pulse OFF time. The sequence must end with 0.  */
void Hardware :: programArbitraryPWM(void) {
    // Calculate PWM register values
    uint8_t dcSeqLen = Settings::dc_seq.size();
    float countTop = round(16.0f * Settings::burst_pd * Settings::burst_dc / 100.0f
                              / dcSeqLen / (centeredPWM + 1));
    uint8_t prescaler = 0;
    while (countTop > 0x7fff && prescaler < 7) { // countTop is a 15-bit register
        prescaler++;
        countTop /= 2;
    }
    countTop = round(countTop);

    static nrf_pwm_values_common_t compValCommon[MAX_SEQ_LEN]; // NEEDS to be in a fixed memory location
    for (unsigned int i = 0; i < dcSeqLen; i++) {
        uint16_t compVal = round(Settings::dc_seq[i] / 255.0f * countTop);
        compValCommon[i] = compVal | polarityMask; // Set MSB to enable output inversion (active low)
    }
    uint32_t off_time_loops = round(dcSeqLen * (100.0f / Settings::burst_dc - 1.0f));
    
    // Set PWM register values
    nrf_pwm_configure(pwmModule, static_cast<nrf_pwm_clk_t>(prescaler),
                      static_cast<nrf_pwm_mode_t>(centeredPWM), countTop);
    
    // Define a duty cycle sequence
    nrf_pwm_sequence_t seq0;
    seq0.length = dcSeqLen;
    seq0.values.p_common = compValCommon;
    seq0.end_delay = off_time_loops;    // For this to work, the final value in the sequence must be 0
    seq0.repeats = 0;

    // Set both sequences to allow looping shortcut
    nrf_pwm_sequence_set(pwmModule, 0, &seq0);
    nrf_pwm_sequence_set(pwmModule, 1, &seq0);
}


// Create a hi-frequency timer (TIMER1) to trigger stim ON/OFF events
void Hardware :: programStimTimer(void) {
    // Calculate timer resolution
    float maxTick = 16.0f * Settings::stim_pd;
    uint8_t prescaler = 0;
    while (maxTick > 0xffffffff && prescaler < 9) {
        prescaler++;
        maxTick /= 2;
    }
    nrf_timer_frequency_t tFreq = static_cast<nrf_timer_frequency_t>(prescaler);

    // Initialize clock
    nrf_timer_frequency_set(stimTimer, tFreq);

    // Calculate compare register values for stim ON/OFF events
    uint32_t on_over  = nrf_timer_us_to_ticks(round(Settings::stim_pd * Settings::stim_dc / 100.0f), tFreq);
    uint32_t off_over = nrf_timer_us_to_ticks(round(Settings::stim_pd), tFreq);

    // Set compare register values
    nrf_timer_cc_set(stimTimer, stimOffChannel, on_over);
    nrf_timer_cc_set(stimTimer, stimOnChannel, off_over);
}


// Create a low-frequency timer (TIMER2) to trigger timeout event
void Hardware :: programTimeoutTimer(void) {
    // Calculate timer resolution
    float maxTick = 16.0e3f * Settings::timeout;
    uint8_t prescaler = 0;
    while (maxTick > 0xffffffff && prescaler < 9) {
        prescaler++;
        maxTick /= 2;
    }
    nrf_timer_frequency_t tFreq = static_cast<nrf_timer_frequency_t>(prescaler);

    // Initialize clock
    nrf_timer_frequency_set(timeoutTimer, tFreq);

    // Calculate compare register values for timeout event
    uint32_t timeout_over = nrf_timer_ms_to_ticks(round(Settings::timeout), tFreq);

    // Set compare register values
    nrf_timer_cc_set(timeoutTimer, timeoutChannel, timeout_over);
}


// Program wave generator fundamental frequency
void Hardware :: programFrequency() {
    waveGen.SetFrequency(REG0, Settings::frequency);
}


// Program burst generator pulse count
void Hardware :: programPulseCount() {
    burstGen.setPulseCount(Settings::pulse_count);
}


// Turn on stimulation
void Hardware :: sonicOn(void) {
    nrf_timer_task_trigger(stimTimer, NRF_TIMER_TASK_CLEAR);     // Clear stim timer
    nrf_timer_task_trigger(timeoutTimer, NRF_TIMER_TASK_CLEAR);  // Clear timeout timer

    waveGen.DisableInternalClock(false);                         // Enable wave generator clock
    waveGen.EnableOutput(true);                                  // Turn on wave generator
    burstGen.disableSleepMode();                                 // Turn on burst generator
    nrf_pwm_enable(pwmModule);                                   // Turn on PWM module
    delay(1);

    nrf_timer_task_trigger(timeoutTimer, NRF_TIMER_TASK_START);  // Start timeout timer
    nrf_timer_task_trigger(stimTimer, NRF_TIMER_TASK_START);     // Start stim timer
    nrf_pwm_task_trigger(pwmModule, NRF_PWM_TASK_SEQSTART0);     // Trigger PWM sequence
}


// Turn off stimulation
void Hardware :: sonicOff(void) {
    nrf_pwm_task_trigger(pwmModule, NRF_PWM_TASK_STOP);          // Stop PWM sequence
    nrf_timer_task_trigger(stimTimer, NRF_TIMER_TASK_STOP);      // Stop stim timer
    nrf_timer_task_trigger(timeoutTimer, NRF_TIMER_TASK_STOP);   // Stop timeout timer
    // nrf_gpiote_task_disable(gpioteModule, ledTask);              // Disable LED auto-control

    nrf_pwm_disable(pwmModule);                                  // Turn off PWM module

    burstGen.enableSleepMode();                                  // Turn off burst generator
    waveGen.EnableOutput(false);                                 // Turn off wave generator
    waveGen.DisableInternalClock(true);                          // Disable wave generator clock
}


// Set the DotStar RGB LED to the specified color
void Hardware :: setRGBLED(uint8_t rVal, uint8_t gVal, uint8_t bVal) {
    dotstar.setPixelColor(0, rVal, gVal, bVal);
    dotstar.show();
}


// Interrupt when the timeout timer triggers, stop bursting, return to IdleState
void Hardware :: timeoutInterrupt() {
    if (nrf_timer_event_check(timeoutTimer, NRF_TIMER_EVENT_COMPARE0)) {
        nrf_timer_event_clear(timeoutTimer, NRF_TIMER_EVENT_COMPARE0);
        StateController::instance().changeState(StateName::IDLE);
    }
}
extern "C" void TIMER2_IRQHandler() {
    Hardware::timeoutInterrupt();
}
