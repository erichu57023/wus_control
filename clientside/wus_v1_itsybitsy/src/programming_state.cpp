#include "programming_state.h"
#include "bursting_state.h"
#include "state_controller.h"

// Return state name
stateName ProgrammingState :: getName(void) {
    return PROGRAMMING_STATE;
}

// Initialize all settings if starting up, otherwise change a particular setting as reported by AdvertisingState
void ProgrammingState :: onEnter(StateController* ctrl) {
    ctrl->set_rgbLED(255, 255, 0); // yellow
    if (!this->initialized) {
        this->initialize(ctrl);
        this->initialized = true;

    } else if (ctrl->settings.updateQueue.key != MutableSetting::NO_CHG){
        this->change_setting(ctrl);
    }
}

// Clear temporary programming variables
void ProgrammingState :: onExit(StateController* ctrl) {
    ctrl->devStatus = DEVICE_OK;
}

// Progress to advertising state if not already connected, otherwise return to idle state
void ProgrammingState :: update(StateController* ctrl) {    
  if (ctrl->devStatus == DEVICE_NO_CONNECT) {
    // Go to advertising if not connected (usually only at program start)
    ctrl->changeState(ADVERTISING_STATE);
    
  } else {
    // Return to idle state if already connected
    ctrl->changeState(IDLE_STATE);
  }
}

// Program default settings for burst and wave generators, and place in standby
void ProgrammingState :: initialize(StateController* ctrl) {
    BurstingState::initialize();

    ctrl->waveGen.Begin();
    ctrl->waveGen.SleepMode(true);
    ctrl->waveGen.ApplySignal(SQUARE_WAVE, REG0, ctrl->settings.frequency);

    ctrl->burstGen.begin();
    ctrl->burstGen.set(ctrl->settings.voltage, ctrl->settings.current_mode, 
                  ctrl->settings.io_mode, ctrl->settings.pulse_count);
    if (ctrl->settings.regulated_mode) {ctrl->burstGen.enableRegulation();}
    if (ctrl->settings.pre_driver_mode) {ctrl->burstGen.enablePreDriver();}
    ctrl->burstGen.enableStandbyMode();
}

// Change a particular setting as reported by AdvertisingState
void ProgrammingState :: change_setting(StateController* ctrl) {
    SettingUpdate& update = ctrl->settings.updateQueue; 

    switch (update.key) {
        case MutableSetting::BURSTPD_CHG:
            ctrl->settings.burst_pd = update.valLong;
            BurstingState::program_PWM();
            break;
            
        case MutableSetting::BURSTDC_CHG:
            ctrl->settings.burst_dc = update.valFloat;
            BurstingState::program_PWM();
            break;

        case MutableSetting::STIMPD_CHG:
            ctrl->settings.stim_pd = update.valLong;
            BurstingState::program_stim_timer();
            break;

        case MutableSetting::STIMDC_CHG:
            ctrl->settings.stim_dc = update.valFloat;
            BurstingState::program_stim_timer();
            break;
        
        case MutableSetting::FREQ_CHG:
            ctrl->settings.frequency = update.valFloat;
            ctrl->waveGen.SetFrequency(REG0, update.valFloat);
            break;
        
        case MutableSetting::TOUT_CHG:
            ctrl->settings.timeout = update.valLong;
            BurstingState::program_timeout_timer();
            break;

        case MutableSetting::VOLT_CHG:
            ctrl->settings.voltage = update.valByte;
            ctrl->burstGen.setVoltage(update.valByte);
            break;

        case MutableSetting::PULSECT_CHG:
            ctrl->settings.pulse_count = update.valByte;
            ctrl->burstGen.setPulseCount(update.valByte);
            break;

        case MutableSetting::DCSEQ_CHG:
            ctrl->settings.dc_seq = update.dcSeq;
            BurstingState::program_PWM();
            break;

        case MutableSetting::NO_CHG:
            break;
    }

    update.key = MutableSetting::NO_CHG;
    update.valLong = 0;
}
