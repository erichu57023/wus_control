#pragma once
#include <Arduino.h>
#include "external/AD9833.hpp"
#include "external/TUSS4470.hpp"
#include "settings.hpp"
#include "config.hpp"
#include <Adafruit_DotStar.h>
extern "C" {
    #include <nrf_timer.h>
    #include <nrf_ppi.h>
    #include <nrf_gpiote.h>
    #include <nrf_pwm.h>
}

// Static hardware interface
class Hardware {
public:
    Hardware() = delete; // Prevent instantiation

    static void initialize(void);
    static void programPWM(void);
    static void programStimTimer(void);
    static void programTimeoutTimer(void);
    static void programFrequency(void);
    static void programPulseCount(void);

    static void sonicOn(void);
    static void sonicOff(void);
    static void setRedLED(bool on);
    static void setRGBLED(uint8_t rVal, uint8_t gVal, uint8_t bVal);

    static void timeoutInterrupt(void);

    static inline AD9833 waveGen{Settings::cs_ad9833, MASTER_CLOCK_EXT};
    static inline TUSS4470 burstGen{Settings::cs_tuss4470};
    
private:
    // Constants
    static inline NRF_EGU_Type* softModule = NRF_EGU0;

    static inline NRF_GPIOTE_Type* gpioteModule = NRF_GPIOTE;
    static inline uint32_t ledOnTask  = nrf_gpiote_task_address_get(gpioteModule, NRF_GPIOTE_TASK_SET_0);
    static inline uint32_t ledOffTask = nrf_gpiote_task_address_get(gpioteModule, NRF_GPIOTE_TASK_CLR_0);

    static inline NRF_TIMER_Type* stimTimer = NRF_TIMER1;
    static constexpr nrf_timer_cc_channel_t stimOffChannel = NRF_TIMER_CC_CHANNEL0;
    static constexpr nrf_timer_cc_channel_t stimOnChannel  = NRF_TIMER_CC_CHANNEL1;

    static inline NRF_TIMER_Type* timeoutTimer = NRF_TIMER2;
    static constexpr nrf_timer_cc_channel_t timeoutChannel = NRF_TIMER_CC_CHANNEL0;

    static inline NRF_PWM_Type* pwmModule = NRF_PWM0;
    static constexpr uint8_t burstPin = Settings::cs_burst_control;
    static constexpr bool burstPinActiveLow = true;
    static constexpr bool centeredPWM = false;
    static constexpr uint16_t polarityMask = burstPinActiveLow ? 0x0000 : 0x8000; // 0 starts period LOW, 1 starts HI

    static inline NRF_PPI_Type* hookModule = NRF_PPI;
    static constexpr nrf_ppi_channel_group_t hookGroup = NRF_PPI_CHANNEL_GROUP0;

    // Mutables
    static inline Adafruit_DotStar dotstar{1, DOTSTAR_SPI_MOSI, DOTSTAR_SPI_CLK, DOTSTAR_BGR};

    static etl::vector<uint16_t, MAX_SEQ_LEN> compareSeq;
    static inline bool _initialized = false;
    
    static void programSimplePWM();
    static void programArbitraryPWM();
};

inline void yield(void) {
    delay(1000); // Calls vTaskDelay in FreeRTOS to sleep the CPU; can be interrupted
};

extern "C" void TIMER2_IRQHandler(void);