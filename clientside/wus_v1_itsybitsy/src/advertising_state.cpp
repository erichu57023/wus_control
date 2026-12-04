#include "advertising_state.h"
#include "state_controller.h"
#include <variant>
#include <string>
#include <array>

stateName AdvertisingState :: getName(void) {
    return ADVERTISING_STATE;
}

void AdvertisingState :: onEnter(StateController* ctrl) {
    ctrl->set_rgbLED(255, 0, 0); // red
    if (!this->initialized) {
        this->initialize(ctrl);
    }
    this->advertise(ctrl);
}

void AdvertisingState :: onExit(StateController* ctrl) {
    ctrl->bf.Advertising.stop();
}

void AdvertisingState :: update(StateController* ctrl) {
    yield();
}

using ScalarValue = std::variant<bool, uint8_t, uint32_t, float>;
struct ScalarSetting {
    BLECharacteristic& bleChar;
    ScalarValue value;
    enum Type {
        Bool,
        U8,
        U32,
        Float
    } valueType;
    std::string description;
};

uint16_t write_scalar(BLECharacteristic& bleChar, ScalarValue value, ScalarSetting::Type valueType) {
    switch (valueType) {
        case ScalarSetting::Bool:
            return bleChar.write8(std::get<bool>(value));
        case ScalarSetting::U8:
            return bleChar.write8(std::get<uint8_t>(value));
        case ScalarSetting::U32:
            return bleChar.write32(std::get<uint32_t>(value));
        case ScalarSetting::Float:
            return bleChar.writeFloat(std::get<float>(value));
    }
    return 0;
}

void AdvertisingState :: initialize(StateController* ctrl) {
    ctrl->bf.autoConnLed(false);

    ctrl->bf.configPrphBandwidth(BANDWIDTH_NORMAL);
    ctrl->bf.begin();
    ctrl->bf.setName(DEVICE_NAME);
    ctrl->bf.setTxPower(0);    // nrf52840 supported values: [-40,-20,-16,-12,-8,-4,0,+2,+3,+4,+5,+6,+7,+8] dB
    ctrl->bf.Periph.setConnectCallback(connect_callback);
    ctrl->bf.Periph.setDisconnectCallback(disconnect_callback);

    // Configure and Start Device Information Service
    this->bledis.setManufacturer("Adafruit Industries");
    this->bledis.setModel("IB-nRF52840-X");
    this->bledis.begin();

    /////////// CONSTANT SETTINGS ///////////
    SettingManager& sets = ctrl->settings;

    // Start a generic service for storing constant settings
    this->constSetServ.begin();

    // Configure and start individual characteristics for each constant setting
    const std::array<ScalarSetting, 8> constChars = {
        ScalarSetting{this->csTUSS4470Char,    sets.cs_tuss4470,       ScalarSetting::U8, "TUSS4470 CS Pin"}, 
        ScalarSetting{this->csAD9833Char,      sets.cs_ad9833,         ScalarSetting::U8, "AD9833 CS Pin"}, 
        ScalarSetting{this->csBurstCTRLChar,   sets.cs_burst_control,  ScalarSetting::U8, "Burst Control Pin"}, 
        ScalarSetting{this->regModeChar,       static_cast<bool>(sets.regulated_mode),    ScalarSetting::Bool, "Regulated Mode"},
        ScalarSetting{this->preDriverModeChar, static_cast<bool>(sets.pre_driver_mode),   ScalarSetting::Bool, "Pre-Driver Mode"}, 
        ScalarSetting{this->currentModeChar,   static_cast<bool>(sets.current_mode),      ScalarSetting::Bool, "Hi-Current Mode"}, 
        ScalarSetting{this->ioModeChar,        static_cast<bool>(sets.io_mode),           ScalarSetting::Bool, "Burst I/O Mode"}, 
        ScalarSetting{this->voltageChar,       sets.voltage,           ScalarSetting::U8, "Voltage"}
    };
    for (auto& constChar : constChars) {
        auto& [bleChar, value, valueType, description] = constChar;
        bleChar.setPermission(SECMODE_OPEN, SECMODE_NO_ACCESS);
        bleChar.setUserDescriptor(description.c_str());
        bleChar.begin();
        (void) write_scalar(bleChar, value, valueType);
    }

    /////////// MUTABLE SETTINGS ///////////
    // Start a generic service for storing mutable settings
    this->mutSetServ.begin();

    // Configure and start individual characteristics for each mutable setting
    const std::array<ScalarSetting, 8> mutableChars = {
        ScalarSetting{ctrl->enableChar,     false,              ScalarSetting::Bool,    "Burst Enabled"}, 
        ScalarSetting{this->pulseCountChar, sets.pulse_count,   ScalarSetting::U8,      "Pulse Count"}, 
        ScalarSetting{this->frequencyChar,  sets.frequency,     ScalarSetting::Float,   "Frequency (Hz)"}, 
        ScalarSetting{this->timeoutChar,    sets.timeout,       ScalarSetting::U32,     "Timeout (ms)"},
        ScalarSetting{this->burstPDChar,    sets.burst_pd,      ScalarSetting::U32,     "Burst Period (us)"}, 
        ScalarSetting{this->stimPDChar,     sets.stim_pd,       ScalarSetting::U32,     "Stim Period (us)"}, 
        ScalarSetting{this->burstDCChar,    sets.burst_dc,      ScalarSetting::Float,   "Burst DC (%)"}, 
        ScalarSetting{this->stimDCChar,     sets.stim_dc,       ScalarSetting::Float,   "Stim DC (%)"}
    };
    for (auto& mutableChar : mutableChars) {
        auto& [bleChar, value, valueType, description] = mutableChar;
        bleChar.setPermission(SECMODE_OPEN, SECMODE_OPEN);
        bleChar.setUserDescriptor(description.c_str());
        bleChar.setWriteCallback(setting_rx_callback);
        bleChar.begin();
        (void) write_scalar(bleChar, value, valueType);
    }

    // Configure service for long variable-length DC sequence characteristic
    this->dcSeqChar.setPermission(SECMODE_OPEN, SECMODE_OPEN);
    this->dcSeqChar.setUserDescriptor("Custom DC Sequence");
    this->dcSeqChar.setWriteCallback(setting_rx_callback);
    this->dcSeqChar.begin();
    this->dcSeqChar.write(sets.dc_seq.arrayPtr, sets.dc_seq.length);

    // Advertising packet
    ctrl->bf.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
    ctrl->bf.Advertising.addTxPower();

    // Include UUIDs
    ctrl->bf.Advertising.addService(this->constSetServ, this->mutSetServ);
    ctrl->bf.ScanResponse.addName();

    ctrl->bf.Advertising.restartOnDisconnect(0);
    ctrl->bf.Advertising.setInterval(32, 244);    // in unit of 0.625 ms
    ctrl->bf.Advertising.setFastTimeout(15);      // number of seconds in fast mode
    
    this->initialized = true;
}

void AdvertisingState :: advertise(StateController* ctrl) {
    ctrl->bf.Advertising.start(0);                // 0 = Don't stop advertising after n seconds
}

void connect_callback(uint16_t conn_handle) {
    StateController* ctrl = StateController::getInstance();
    ctrl->connection = conn_handle;
    ctrl->devStatus = DEVICE_OK;
    ctrl->changeState(IDLE_STATE);
}

void disconnect_callback(uint16_t conn_handle, uint8_t reason) {
    (void) conn_handle;
    (void) reason;
    StateController* ctrl = StateController::getInstance();
    ctrl->devStatus = DEVICE_NO_CONNECT; 
    ctrl->changeState(ADVERTISING_STATE);
}

void setting_rx_callback(uint16_t conn_handle, BLECharacteristic* chr, uint8_t* data, uint16_t len) {
    StateController* ctrl = StateController::getInstance();

    // Identify source UUID
    uint16_t rx_uuid = 0;
    chr->uuid.get(&rx_uuid);

    if (rx_uuid == ENABLE_UUID) {
        if (data[0]) {
            ctrl->changeState(BURSTING_STATE);
        } else {
            ctrl->changeState(IDLE_STATE);
        }
        return;
    
    } else {
        ctrl->devStatus = DEVICE_INTERRUPT;
        SettingUpdate newSetting;
        newSetting.key = static_cast<MutableSetting>(rx_uuid);;
        switch (newSetting.key) {
            // uint32_t settings
            case MutableSetting::BURSTPD_CHG:
            case MutableSetting::STIMPD_CHG:
            case MutableSetting::TOUT_CHG:
                memcpy(&newSetting.valLong, data, sizeof(uint32_t));
                break;
                
            // float settings
            case MutableSetting::BURSTDC_CHG:
            case MutableSetting::STIMDC_CHG:
            case MutableSetting::FREQ_CHG:
                memcpy(&newSetting.valFloat, data, sizeof(float));
                break;

            case MutableSetting::PULSECT_CHG:
                memcpy(&newSetting.valByte, data, sizeof(uint8_t));
                break;

            case MutableSetting::DCSEQ_CHG:
                DCSequence dcSeq;
                dcSeq.length = len;
                dcSeq.arrayPtr = data;
                newSetting.dcSeq = dcSeq;
                break;

            case MutableSetting::NO_CHG:
                newSetting.valLong = 0;
                break;
        }
        ctrl->settings.updateQueue = newSetting;
        ctrl->changeState(PROGRAMMING_STATE);
    }    
}