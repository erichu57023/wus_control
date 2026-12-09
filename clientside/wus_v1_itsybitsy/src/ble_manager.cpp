#include "ble_manager.hpp"
#include "config.hpp"
#include "settings.hpp"
#include "state/state_controller.hpp"
#include <etl/variant.h>
#include <etl/overload.h>

RUNS_ONCE void BLEManager :: initialize() {
    if (_initialized) { return; }
    
    bf.begin();
    bf.autoConnLed(false);
    bf.configPrphBandwidth(BANDWIDTH_NORMAL);
    bf.setName(Default::DEVICE_NAME.data());
    bf.setTxPower(0);    // nrf52840 supported values: [-40,-20,-16,-12,-8,-4,0,+2,+3,+4,+5,+6,+7,+8] dB
    bf.Periph.setConnectCallback(connectCallback);
    bf.Periph.setDisconnectCallback(disconnectCallback);

    // Device Information Service
    bledis.setManufacturer("Adafruit Industries");
    bledis.setModel("IB-nRF52840-X");
    bledis.begin();

    // Start a generic service for storing constant settings
    constSetServ.setUuid(ServiceUUID::CONSTANT);
    constSetServ.begin();

    // Configure and start individual characteristics for each constant setting
    addSettingChar(ConstSetUUID::CS_TUSS4470,     "TUSS4470 CS Pin",   false);
    addSettingChar(ConstSetUUID::CS_AD9833,       "AD9833 CS Pin",     false); 
    addSettingChar(ConstSetUUID::CS_BURST_CTRL,   "Burst Control Pin", false); 
    addSettingChar(ConstSetUUID::REGULATED_MODE,  "Regulated Mode",    false); 
    addSettingChar(ConstSetUUID::PRE_DRIVER_MODE, "Pre-Driver Mode",   false); 
    addSettingChar(ConstSetUUID::CURRENT_MODE,    "Hi-Current Mode",   false); 
    addSettingChar(ConstSetUUID::IO_MODE,         "Burst I/O Mode",    false); 
    addSettingChar(ConstSetUUID::VOLTAGE,         "Voltage",           false);

    // Start a generic service for storing mutable settings
    mutSetServ.setUuid(ServiceUUID::MUTABLE);
    mutSetServ.begin();

    // Configure and start individual characteristics for each mutable setting
    addSettingChar(MutSetUUID::ENABLE,    "Burst Enabled",      true);
    addSettingChar(MutSetUUID::PULSE_CT,  "Pulse Count",        true);
    addSettingChar(MutSetUUID::FREQUENCY, "Frequency (Hz)",     true);
    addSettingChar(MutSetUUID::TIMEOUT,   "Timeout (ms)",       true);
    addSettingChar(MutSetUUID::BURST_PD,  "Burst Period (us)",  true);
    addSettingChar(MutSetUUID::STIM_PD,   "Stim Period (us)",   true);
    addSettingChar(MutSetUUID::BURST_DC,  "Burst DC (%)",       true);
    addSettingChar(MutSetUUID::STIM_DC,   "Stim DC (%)",        true);
    addSettingChar(MutSetUUID::DC_SEQ,    "Custom DC Sequence", true);

    // Configure advertising packet
    bf.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
    bf.Advertising.addTxPower();
    bf.Advertising.addService(constSetServ, mutSetServ);
    bf.ScanResponse.addName();

    bf.Advertising.restartOnDisconnect(0);
    bf.Advertising.setInterval(32, 244);    // in unit of 0.625 ms
    bf.Advertising.setFastTimeout(15);      // number of seconds in fast mode

    _initialized = true;
}


void BLEManager :: startAdvertisement() { bf.Advertising.start(0); } // 0 = Don't stop advertising after n seconds
void BLEManager :: stopAdvertisement()  { bf.Advertising.stop(); }
void BLEManager :: writeBurstState(bool burstState) {
    mutChars[MutSetUUID::ENABLE].write8(burstState);
}


RUNS_ONCE void BLEManager :: addSettingChar(uint16_t uuid, const char* desc, bool isWritable) {
    BLECharacteristic* bleChar;
    if (isWritable) {
        bleChar = &(mutChars[uuid]);
        bleChar->setProperties(BLERead + BLEWriteWithoutResponse + BLENotify);
        bleChar->setPermission(SECMODE_OPEN, SECMODE_OPEN);
        bleChar->setWriteCallback(settingRXCallback);
    } else {
        bleChar = &(constChars[uuid]);
        bleChar->setProperties(BLERead);
        bleChar->setPermission(SECMODE_OPEN, SECMODE_NO_ACCESS);
    }

    bleChar->setUuid(uuid);
    bleChar->setUserDescriptor(desc);

    SettingPtr settingPtr = Settings::getSettingPtr(uuid);
    
    // Set characteristic field length based on setting type
    static auto setFieldSizeVisitor = etl::overload(
        [](etl::monostate){},
        [&bleChar](const bool*)     { bleChar->setFixedLen(1); }, 
        [&bleChar](const uint8_t*)  { bleChar->setFixedLen(1); }, 
        [&bleChar](const uint32_t*) { bleChar->setFixedLen(4); }, 
        [&bleChar](const float*)    { bleChar->setFixedLen(4); }, 
        [&bleChar](etl::ivector<uint8_t>* vPtr) { bleChar->setMaxLen(vPtr->capacity()); }
    );
    etl::visit(setFieldSizeVisitor, settingPtr);
    bleChar->begin();

    // Write initial data to characteristic
    static auto writeVisitor = etl::overload(
        [](etl::monostate){},
        [&bleChar](const bool* bPtr)       { bleChar->write8(*bPtr); }, 
        [&bleChar](const uint8_t* u8Ptr)   { bleChar->write8(*u8Ptr); }, 
        [&bleChar](const uint32_t* u32Ptr) { bleChar->write32(*u32Ptr); }, 
        [&bleChar](const float* fPtr)      { bleChar->writeFloat(*fPtr); }, 
        [&bleChar](etl::ivector<uint8_t>* vPtr) {
            bleChar->write(vPtr->data(), vPtr->size()); 
        }
    );
    etl::visit(writeVisitor, settingPtr);
}


void BLEManager :: connectCallback(uint16_t conn_handle) {
    _connHandle = conn_handle;
    StateController::instance().onConnect();
}

void BLEManager :: disconnectCallback(uint16_t /*conn_handle*/, uint8_t /*reason*/) {
    _connHandle = 0;
    StateController::instance().onDisconnect();
}

void BLEManager :: settingRXCallback(uint16_t conn_handle, BLECharacteristic* chr, uint8_t* data, uint16_t len) {
    uint16_t rx_uuid;
    chr->uuid.get(&rx_uuid);    // Identify source UUID
    StateController::instance().onSettingReceived(static_cast<MutSetUUID::Type>(rx_uuid), data, len);
}
