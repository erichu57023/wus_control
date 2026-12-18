#include "hw_manager.hpp"
#include "state_controller.hpp"
#include "ble_manager.hpp"
#include <hal/nrf_power.h>
#include <hal/nrf_gpio.h>
#include <hal/nrf_egu.h>
#include <SPI.h>

/* Initialize all settings only once, at true startup */
RUNS_ONCE void Hardware :: initialize() {
    if (_initialized) { return; }
    
    initializeDevice();
    initializeBurstSettings();

    _initialized = false;
}


RUNS_ONCE void Hardware :: initializeDevice() {    
    // Enable dc-dc converter for power efficiency
    nrf_power_dcdcen_set(NRF_POWER, true);
    delay(1); // Short delay to allow externals to power up

    // Enable RGB LED and turn off
    nrf_gpio_cfg_output(LED_RED_GPIO);
    nrf_gpio_cfg_output(LED_GRN_GPIO);
    nrf_gpio_cfg_output(LED_BLU_GPIO);
    setRGBLED(false, false, false);

    // Initialize pin directions
    SPI.setPins(0xFF, SCK, MOSI);   // Detach MISO pin (as it is used for CS_AD9833)
    nrf_gpio_cfg_input(PWR_GOOD_GPIO, NRF_GPIO_PIN_PULLUP); // PWR_GOOD is a open-drain chip output (#TODO: implement PWR_GOOD)
    nrf_gpio_cfg_output(burstPin);  // Configure burst pin as output
    nrf_gpio_pin_clear(burstPin);   // Default OFF
    nrf_gpio_cfg_output(armingPin); // Configure arming pin as output
    nrf_gpio_pin_clear(armingPin);  // Default OFF

    // Enable wave generator
    waveGen.begin();
    waveGen.disableDAC();           // Will remain disabled permanently for square wave outputs
    waveGen.disableInternalClock();

    // Enable rail feedback injector
    railFBX.begin(); // 1.25V fb at initialization -> 7.7V rail
    railFBX.useInternalReference();

    // Turn off flash to save power
    flashPowerDown();

    // Pull up on shutdown pin to avoid unexpected triggers, and attach shutdown interrupt
    nrf_gpio_cfg_input(SHUTDOWN_GPIO, NRF_GPIO_PIN_PULLUP); // Pullup input to avoid unexpected triggers
    delay(15);
    if (nrf_gpio_pin_read(SHUTDOWN_GPIO)) {
        // Note: MUST use ISR_DEFERRED to schedule a deferred callback in separate FreeRTOS thread
        (void) attachInterrupt(SHUTDOWN_PIN, shutdown, FALLING | ISR_DEFERRED); // Attach shutdown as interrupt if switch is ON
    } else {
        shutdown(); // Immediately shutdown if switch is OFF
    }
}


RUNS_ONCE void Hardware :: initializeBurstSettings() {
    // Set up GPIOTE on red LED, default OFF
    nrf_gpiote_task_configure(gpioteModule, ledChannel, LED_RED_GPIO, 
                              NRF_GPIOTE_POLARITY_TOGGLE, NRF_GPIOTE_INITIAL_VALUE_HIGH);    

    waveGen.setFrequency(Settings::frequency * 2); // Set internal frequency to double the fundamental...
    waveGen.setWaveform(Waveform::HALF_SQUARE);    // ... and run through a divider to improve jitter
    programVoltage();   // Set voltage
    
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
    nrf_timer_shorts_enable(stimTimer, NRF_TIMER_SHORT_COMPARE1_CLEAR_MASK);   // Loop on full stim period
    programStimTimer();

    // Set up timeout timer for automatic return to idle state after stimulation
    nrf_timer_mode_set(timeoutTimer, NRF_TIMER_MODE_TIMER);
    nrf_timer_bit_width_set(timeoutTimer, NRF_TIMER_BIT_WIDTH_32);
    nrf_timer_shorts_enable(timeoutTimer, NRF_TIMER_SHORT_COMPARE0_STOP_MASK | NRF_TIMER_SHORT_COMPARE0_CLEAR_MASK); // Stop and clear on timeout
    nrf_timer_int_enable(timeoutTimer, NRF_TIMER_INT_COMPARE0_MASK); // Enable timeout interrupt
    NVIC_SetPriority(TIMER2_IRQn, 5); // Set low priority to avoid interrupt conflicts
    NVIC_EnableIRQ(TIMER2_IRQn);
    programTimeoutTimer();

    // Set up PPI hooks for automatic triggering of events
    nrf_ppi_channel_t pulseOnHook   = NRF_PPI_CHANNEL0;
    nrf_ppi_channel_t pulseOffHook  = NRF_PPI_CHANNEL1;
    nrf_ppi_channel_t softOnHook1   = NRF_PPI_CHANNEL2;
    nrf_ppi_channel_t softOnHook2   = NRF_PPI_CHANNEL3;
    nrf_ppi_channel_t softOnHook3   = NRF_PPI_CHANNEL4;
    nrf_ppi_channel_t softOffHook1  = NRF_PPI_CHANNEL5;
    nrf_ppi_channel_t softOffHook2  = NRF_PPI_CHANNEL6;
    nrf_ppi_channel_t timeoutHook   = NRF_PPI_CHANNEL7;
    
    uint32_t softOnEvt            = nrf_egu_event_address_get(softModule, NRF_EGU_EVENT_TRIGGERED0);
    uint32_t softOffEvt           = nrf_egu_event_address_get(softModule, NRF_EGU_EVENT_TRIGGERED1);
    uint32_t pulseDCOverEvt       = nrf_timer_event_address_get(stimTimer, NRF_TIMER_EVENT_COMPARE0);
    uint32_t pulseNewPrdEvt       = nrf_timer_event_address_get(stimTimer, NRF_TIMER_EVENT_COMPARE1);
    uint32_t timeoutEvt           = nrf_timer_event_address_get(timeoutTimer, NRF_TIMER_EVENT_COMPARE0);
    uint32_t stimTimerClearTsk    = nrf_timer_task_address_get(stimTimer, NRF_TIMER_TASK_CLEAR);
    uint32_t stimTimerStartTsk    = nrf_timer_task_address_get(stimTimer, NRF_TIMER_TASK_START);
    uint32_t stimTimerStopTsk     = nrf_timer_task_address_get(stimTimer, NRF_TIMER_TASK_STOP);
    uint32_t timeoutTimerClearTsk = nrf_timer_task_address_get(timeoutTimer, NRF_TIMER_TASK_CLEAR);
    uint32_t timeoutTimerStartTsk = nrf_timer_task_address_get(timeoutTimer, NRF_TIMER_TASK_START);
    uint32_t timeoutTimerStopTsk  = nrf_timer_task_address_get(timeoutTimer, NRF_TIMER_TASK_STOP);
    uint32_t pwmStartTask         = nrf_pwm_task_address_get(pwmModule, NRF_PWM_TASK_SEQSTART0);
    uint32_t pwmStopTask          = nrf_pwm_task_address_get(pwmModule, NRF_PWM_TASK_STOP);

    // When stim reaches full period: start PWM, LED ON
    nrf_ppi_channel_and_fork_endpoint_setup(hookModule, pulseOnHook, pulseNewPrdEvt, pwmStartTask, ledOnTask);                   

    // When stim on-time is complete: stop PWM, LED OFF
    nrf_ppi_channel_and_fork_endpoint_setup(hookModule, pulseOffHook, pulseDCOverEvt, pwmStopTask, ledOffTask);

    // If software initiates bursting: clear stim and timeout timers, start both timers, start PWM, LED ON
    nrf_ppi_channel_and_fork_endpoint_setup(hookModule, softOnHook1, softOnEvt, stimTimerClearTsk, timeoutTimerClearTsk);
    nrf_ppi_channel_and_fork_endpoint_setup(hookModule, softOnHook2, softOnEvt, stimTimerStartTsk, timeoutTimerStartTsk);
    nrf_ppi_channel_and_fork_endpoint_setup(hookModule, softOnHook3, softOnEvt, pwmStartTask, ledOnTask);

    // If software stops bursting: stop stim and timeout timers, stop PWM, LED OFF
    nrf_ppi_channel_and_fork_endpoint_setup(hookModule, softOffHook1, softOffEvt, stimTimerStopTsk, timeoutTimerStopTsk);
    nrf_ppi_channel_and_fork_endpoint_setup(hookModule, softOffHook2, softOffEvt, pwmStopTask, ledOffTask);

    // If timeout stops bursting: immediately stop PWM, LED OFF; interrupt will then call sonicOff()
    nrf_ppi_channel_and_fork_endpoint_setup(hookModule, timeoutHook, timeoutEvt, pwmStopTask, ledOffTask);
    
    // Place all 8 hooks into a group
    nrf_ppi_channels_include_in_group(hookModule, 0b11111111, hookGroup);
}


// Set up PWM based on whether a DC sequence is specified by the user
void Hardware :: programPWM() {
    if (Settings::dc_seq.size() <= 1) {
        programSimplePWM();    // DC sequence ignored
    } else {
        programArbitraryPWM(); // DC sequence used
    }
}


// Set up a constant duty cycle PWM output.
void Hardware :: programSimplePWM() {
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
void Hardware :: programArbitraryPWM() {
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


// Update the rail voltage, to apply immediately
void Hardware :: programVoltage() {
    float vClamped = constrain(Settings::voltage, MIN_AMP_VOLTAGE, MAX_AMP_VOLTAGE);
    railFBX.push(getFBXVoltage(vClamped));
}


// Create a hi-frequency timer (TIMER1) to trigger stim ON/OFF events
void Hardware :: programStimTimer() {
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


// Program wave generator fundamental frequency (assumes frequency < MASTER_CLOCK_EXT/4)
void Hardware :: programFrequency() {
    waveGen.setFrequency(Settings::frequency * 2); 
}


// Turn on stimulation
void Hardware :: sonicOn(void) {
    nrf_gpio_pin_set(armingPin);         // Power up external devices
    nrf_gpiote_task_enable(gpioteModule, ledChannel); // Enable LED auto-control

    waveGen.enableInternalClock();       // Enable wave generator clock
    waveGen.enableOutput();              // Turn on wave generator
    nrf_pwm_enable(pwmModule);           // Turn on PWM module
    nrf_ppi_group_enable(hookModule, hookGroup); // Enable all PPI hooks
    delay(5);   // Allow time for arming

    constexpr nrf_egu_task_t softOnTsk = NRF_EGU_TASK_TRIGGER0;
    nrf_egu_task_trigger(softModule, softOnTsk); // Hardware trigger to begin bursting
}


// Turn off stimulation
void Hardware :: sonicOff(void) {
    nrf_gpiote_task_disable(gpioteModule, ledChannel); // Disable LED auto-control

    constexpr nrf_egu_task_t softOffTsk = NRF_EGU_TASK_TRIGGER1;
    nrf_egu_task_trigger(softModule, softOffTsk); // Hardware trigger to stop bursting

    // Disable components for power saving
    nrf_pwm_disable(pwmModule);          // Turn off PWM module
    waveGen.disableOutput();             // Turn off wave generator
    waveGen.disableInternalClock();      // Disable wave generator clock
    nrf_gpio_pin_clear(armingPin);       // Power down external devices 
}


// Set the common-anode RGB LED to the specified color
void Hardware :: setRGBLED(bool rON, bool gON, bool bON) {
    nrf_gpio_pin_write(LED_RED_GPIO, !rON);
    nrf_gpio_pin_write(LED_GRN_GPIO, !gON);
    nrf_gpio_pin_write(LED_BLU_GPIO, !bON);
}


// Interrupt when the timeout timer triggers, stop bursting, return to IdleState
void Hardware :: timeoutInterrupt() {
    if (nrf_timer_event_check(timeoutTimer, NRF_TIMER_EVENT_COMPARE0)) {
        nrf_timer_event_clear(timeoutTimer, NRF_TIMER_EVENT_COMPARE0);
        StateController::changeState(StateName::IDLE);
    }
}
extern "C" void TIMER2_IRQHandler() {
    Hardware::timeoutInterrupt();
}


// Disable the external 2MB QSPI flash when not in use
void Hardware :: flashPowerDown() {
    flashQSPI.begin();
    flashQSPI.runCommand(0xB9); // Enter Deep Power-Down
    flashQSPI.end();
}


// Shut down the device
void Hardware :: shutdown() {
    detachInterrupt(SHUTDOWN_PIN); // Remove interrupt on the pin
    switch (StateController::getState()) {
        using enum StateName;
        case ADVERTISING:
            BLEManager::stopAdvertisement();
            break;
        case BURSTING:
            sonicOff();
        default:
            break;
    }
    setRGBLED(false, false, false);
    
    // Set the shutdown pin as a SENSE input to allow wakeup from deep sleep
    nrf_gpio_cfg_sense_input(SHUTDOWN_GPIO, NRF_GPIO_PIN_PULLDOWN, NRF_GPIO_PIN_SENSE_HIGH);
    Serial.flush();
    
    // Turn off chip
    uint32_t err = sd_power_system_off();          // Should not return if successful
    if (err == NRF_ERROR_SOFTDEVICE_NOT_ENABLED) { // Only returns if SoftDevice is not enabled
        nrf_power_system_off(NRF_POWER);           // Direct hardware shutoff command
    }

    while (true) {
        setRGBLED(true, false, false);
        delay(1000);
        setRGBLED(false, false, false);
        delay(1000);
    };
}
