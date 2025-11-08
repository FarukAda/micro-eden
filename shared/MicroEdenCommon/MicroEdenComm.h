#ifndef MICROEDENCOMM_H
#define MICROEDENCOMM_H

#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>
#include "MicroEdenLib.h"

typedef void (*MessageCallback)(const uint8_t *sender_mac, const MEMessage *message);

class MicroEdenComm {
    public:
        MicroEdenComm();
        bool initialize(MEDevices::Device device_id);
        void getLocalMac(uint8_t *mac);
        void printMacAddress(const uint8_t *mac);
        void setMessageCallback(MessageCallback callback);
        bool addPeer(const uint8_t* mac);
        bool removePeer(const uint8_t* mac);
        bool sendMessage(const uint8_t* mac, const MEMessage& message);
        static bool compareMac(const uint8_t *a, const uint8_t *b);
    
    private:
        bool initialized;
        MEDevices::Device device_id;
        MessageCallback message_callback;
        static void onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status);
        static void onDataReceived(const uint8_t *mac_addr, const uint8_t *data, int len);
        static MicroEdenComm* instance;
};

#endif // MICROEDENCOMM_H
