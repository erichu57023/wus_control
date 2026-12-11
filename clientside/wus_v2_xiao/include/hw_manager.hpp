#pragma once
#include "external/AD9833.hpp"
#include "external/LTC2630.hpp"
#include "settings.hpp"
#include "config.hpp"
#include <nrf_timer.h>
#include <nrf_ppi.h>
#include <nrf_gpiote.h>
#include <nrf_pwm.h>
#include <Adafruit_SPIFlash.h>
#include <flash_devices.h>

// Static hardware interface
class Hardware {
public:
    Hardware() = delete; // Prevent instantiation

    static void initialize(void);
    static void programPWM(void);
    static void programVoltage(void);
    static void programFrequency(void);
    static void programStimTimer(void);
    static void programTimeoutTimer(void);

    static void sonicOn(void);
    static void sonicOff(void);
    static void setRGBLED(bool rON, bool gON, bool bON);

    static void timeoutInterrupt(void);
    static void shutdown(void);
    
private:
    // Constants
    static inline NRF_EGU_Type* softModule = NRF_EGU0;

    static inline NRF_GPIOTE_Type* gpioteModule = NRF_GPIOTE;

    static constexpr uint32_t shutdownChannel = 0;
    static inline uint32_t shutdownEvt   = nrf_gpiote_task_address_get(gpioteModule, NRF_GPIOTE_TASK_SET_0);
    static inline uint32_t wakeUpEvt     = nrf_gpiote_task_address_get(gpioteModule, NRF_GPIOTE_TASK_CLR_0);
    static constexpr uint32_t ledChannel = 1;
    static inline uint32_t ledOnTask     = nrf_gpiote_task_address_get(gpioteModule, NRF_GPIOTE_TASK_SET_1);
    static inline uint32_t ledOffTask    = nrf_gpiote_task_address_get(gpioteModule, NRF_GPIOTE_TASK_CLR_1);

    static inline NRF_TIMER_Type* stimTimer = NRF_TIMER1;
    static constexpr nrf_timer_cc_channel_t stimOffChannel = NRF_TIMER_CC_CHANNEL0;
    static constexpr nrf_timer_cc_channel_t stimOnChannel  = NRF_TIMER_CC_CHANNEL1;

    static inline NRF_TIMER_Type* timeoutTimer = NRF_TIMER2;
    static constexpr nrf_timer_cc_channel_t timeoutChannel = NRF_TIMER_CC_CHANNEL0;

    static inline NRF_PWM_Type* pwmModule = NRF_PWM0;
    static constexpr uint8_t armingPin = PWR_ENABLE_GPIO;
    static constexpr uint8_t burstPin  = BURST_PWM_GPIO;
    static constexpr bool burstPinActiveLow = false;
    static constexpr bool centeredPWM = true;
    static constexpr uint16_t polarityMask = burstPinActiveLow ? 0x0000 : 0x8000; // 0 starts period LOW, 1 starts HI

    static inline NRF_PPI_Type* hookModule = NRF_PPI;
    static constexpr nrf_ppi_channel_group_t hookGroup = NRF_PPI_CHANNEL_GROUP0;

    // Mutables
    static inline AD9833 waveGen{CS_AD9833_GPIO, MASTER_CLOCK_EXT};
    static inline LTC2630 railFBX{CS_FBX_GPIO};

    static etl::vector<uint16_t, MAX_SEQ_LEN> compareSeq;
    static inline bool _initialized = false;
    
    static void initializeDevice(void);
    static void initializeBurstSettings(void);

    static void programSimplePWM(void);
    static void programArbitraryPWM(void);

    static inline Adafruit_FlashTransport_QSPI flashQSPI;
    // static inline Adafruit_SPIFlash flash{&flashQSPI};
    static void flashPowerDown(void);
};

inline void yield(void) {
    delay(1000); // Calls vTaskDelay in FreeRTOS to sleep the CPU; can be interrupted
};

extern "C" void TIMER2_IRQHandler(void);