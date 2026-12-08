#pragma once

#include <bluefruit.h>
#include <etl/unordered_map.h>
#include <etl/vector.h>

// Forward declarations
class StateController;

// Static interface for the BLE module
class BLEManager {
    public:
        BLEManager() = delete; // Prevent instantiation

        static void initialize(void);
        static void startAdvertisement(void);
        static void stopAdvertisement(void);
        static void writeBurstState(bool burstState);

    private:
        static inline bool _initialized = false;
        static inline uint16_t _connHandle = 0;

        static inline AdafruitBluefruit& bf = Bluefruit;
        static inline BLEService constSetServ, mutSetServ;
        static inline etl::unordered_map<uint16_t, BLECharacteristic, 8> constChars;
        static inline etl::unordered_map<uint16_t, BLECharacteristic, 9> mutChars;
        // static inline BLEDis bledis;

        static void addSettingChar(uint16_t uuid, const char* desc, bool isWritable);

        // Callback functions
        static void connectCallback(uint16_t conn_handle);
        static void disconnectCallback(uint16_t conn_handle, uint8_t reason);
        static void settingRXCallback(uint16_t conn_hdl, BLECharacteristic* chr, uint8_t* data, uint16_t len);
};
