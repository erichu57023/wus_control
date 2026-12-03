#include "advertising_state.h"
#include "state_controller.h"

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

void AdvertisingState :: initialize(StateController* ctrl) {
    #define RD_WTNR_NOTIFY 0b00010110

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

    // Configure and start a generic service for storing constant settings
    this->constSetServ = BLEService(CONST_SETTING_SRV_UUID);
    this->constSetServ.begin();

    // Configure and start individual characteristics for each setting, read-only
    const BLECharacteristic constSets[] = {this->csTUSS4470Set, this->csAD9833Set, this->csBurstCTRLSet, this->regModeSet,
                                           this->preDriverModeSet, this->currentModeSet, this->ioModeSet}; 
    const uint16_t constSetUUIDs[] = {TUSS4470_UUID, AD9833_UUID, BURST_CTRL_UUID, REGULATED_MODE_UUID,
                                      PRE_DRIVER_MODE_UUID, CURRENT_MODE_UUID, IO_MODE_UUID};
    const uint8_t  constSetVals[]  = {sets.cs_tuss4470, sets.cs_ad9833, sets.cs_burst_control, sets.regulated_mode,
                                      sets.pre_driver_mode, sets.current_mode, sets.io_mode};
    String constSetDescs[] = {"TUSS4470 CS Pin", "AD9833 CS Pin", "Burst Control Pin", "Regulated Mode",
                              "Pre-Driver Mode", "Hi-Current Mode", "Burst I/O Mode"};
    for (unsigned int i = 0; i < sizeof(constSetUUIDs) / 2; i++) {
        BLECharacteristic constSet = constSets[i];
        constSet = BLECharacteristic(constSetUUIDs[i], CHR_PROPS_READ, 1, true); // Assumes all constant settings are 1 byte
        constSet.setPermission(SECMODE_OPEN, SECMODE_NO_ACCESS);
        constSet.setUserDescriptor(constSetDescs[i].c_str());
        constSet.begin();
        constSet.write8(constSetVals[i]);
    }

    /////////// MUTABLE SETTINGS ///////////
    // Configure and start a generic service for storing constant settings
    this->mutSetServ = BLEService(MUT_SETTING_SRV_UUID);
    this->mutSetServ.begin();

    // Configure and start a generic service for storing small mutable (runtime) settings
    BLECharacteristic* mutSets[] = {&ctrl->reportEnabled, &this->voltageSet, &this->pulseCountSet, &this->frequencySet, &this->timeoutSet,
                                    &this->burstPDSet, &this->stimPDSet, &this->burstDCSet, &this->stimDCSet}; 
    const uint16_t mutSetUUIDs[] = {ENABLE_UUID, VOLTAGE_UUID, PULSE_CT_UUID, FREQUENCY_UUID, TIMEOUT_UUID,
                                    BURST_PD_UUID, STIM_PD_UUID, BURST_DC_UUID, STIM_DC_UUID};
    uint32_t freqInt, burstDCInt, stimDCInt;  // Floats need to be bit-cast to uint32
    memcpy(&freqInt,    (const float*) &sets.frequency,  4);
    memcpy(&burstDCInt, (const float*) &sets.burst_dc,   4);
    memcpy(&stimDCInt,  (const float*) &sets.stim_dc,    4);
    const uint32_t mutSetVals[]  = {0, sets.voltage, sets.pulse_count, freqInt, sets.timeout,
                                    sets.burst_pd, sets.stim_pd, burstDCInt, stimDCInt};
    const uint8_t mutSetLens[]  = {1, 1, 1, 4, 4, 4, 4, 4, 4};
    char mutSetDescs[][18] = {"Burst Enabled", "Voltage", "Pulse Count", "Frequency (Hz)", "Timeout (ms)",
                              "Burst Period (us)", "Stim Period (us)", "Burst DC (%)", "Stim DC (%)"};
    for (unsigned int i = 0; i < sizeof(mutSetUUIDs) / 2; i++) {
        BLECharacteristic* mutSet = mutSets[i];
        *mutSet = BLECharacteristic(mutSetUUIDs[i], RD_WTNR_NOTIFY, mutSetLens[i], true);
        mutSet->setPermission(SECMODE_OPEN, SECMODE_OPEN);
        mutSet->setUserDescriptor(mutSetDescs[i]);
        mutSet->setWriteCallback(setting_rx_callback);
        mutSet->begin();
        mutSet->write32(mutSetVals[i]);
    }

    // Configure service for long variable-length DC sequence characteristic
    BLECharacteristic* dcSeqChar = &this->dcSeqSet;
    *dcSeqChar = BLECharacteristic(DCSEQ_UUID, RD_WTNR_NOTIFY, sets.dc_seq.length, false);
    dcSeqChar->setPermission(SECMODE_OPEN, SECMODE_OPEN);
    dcSeqChar->setUserDescriptor("Custom DC Sequence");
    dcSeqChar->setWriteCallback(setting_rx_callback);
    dcSeqChar->begin();
    dcSeqChar->write(sets.dc_seq.arrayPtr, sets.dc_seq.length);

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

            case MutableSetting::VOLT_CHG:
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