#include "MicroEdenComm.h"

// Initialize static instance pointer
MicroEdenComm *MicroEdenComm::instance = nullptr;

// Initialize the communication module
MicroEdenComm::MicroEdenComm() : initialized(false), device_id(MEDevices::Device::Count), message_callback(nullptr)
{
    if (instance == nullptr)
    {
        instance = this;
    }
}

bool MicroEdenComm::initialize(MEDevices::Device device_id)
{
    Serial.println("----------------------------- Communication Controller -----------------------------");
    if (initialized)
    {
        return true;
    }

    this->device_id = device_id;

    // Set device to AP mode
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();

    uint8_t local_mac[6];
    getLocalMac(local_mac);
    Serial.print("Local MAC Address: ");
    printMacAddress(local_mac);

    if (esp_now_init() != ESP_OK)
    {
        Serial.println("Error initializing ESP-NOW");
        return false;
    }

    esp_now_register_send_cb(onDataSent);
    esp_now_register_recv_cb(onDataReceived);

    initialized = true;

    Serial.println("----------------------------- Communication Controller -----------------------------");
    return true;
}

// Retrieve and print the local MAC address
void MicroEdenComm::getLocalMac(uint8_t *mac)
{
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
}

void MicroEdenComm::printMacAddress(const uint8_t *mac)
{
    for (int i = 0; i < 6; ++i)
    {
        if (mac[i] < 16)
        {
            Serial.print("0");
        }
        Serial.print(mac[i], HEX);
        if (i < 5)
        {
            Serial.print(":");
        }
    }
    Serial.println();
}

// Add a new peer to the ESP-NOW network
bool MicroEdenComm::addPeer(const uint8_t *mac)
{
    esp_now_peer_info_t peerInfo = {};
    memcpy(peerInfo.peer_addr, mac, 6);
    peerInfo.channel = 0;
    peerInfo.encrypt = false;

    if (esp_now_add_peer(&peerInfo) != ESP_OK)
    {
        Serial.println("Failed to add peer");
        return false;
    }
    return true;
}

// Remove a peer from the ESP-NOW network
bool MicroEdenComm::removePeer(const uint8_t *mac)
{
    if (esp_now_del_peer(mac) != ESP_OK)
    {
        Serial.println("Failed to remove peer");
        return false;
    }
    return true;
}

// Send a message to a specific MAC address
bool MicroEdenComm::sendMessage(const uint8_t *mac, const MEMessage &message)
{
    // payload length is message.size, total on-the-wire length is 5(header) + payload
    const uint8_t header_len = 5;
    if (message.size > MAX_MESSAGE_SIZE) {
        Serial.println("Message size exceeds MAX_MESSAGE_SIZE");
        return false;
    }
    uint16_t len = header_len + message.size;
    if (len == 0 || len > 250) {
        Serial.println("Invalid ESPNOW length");
        return false;
    }

    uint8_t buffer[5 + MAX_MESSAGE_SIZE];
    buffer[0] = message.version;
    buffer[1] = message.sender;
    buffer[2] = message.domain;
    buffer[3] = message.type;
    buffer[4] = message.size;
    if (message.size) {
        memcpy(buffer + header_len, message.payload, message.size);
    }

    esp_err_t result = esp_now_send(mac, buffer, len);
    if (result != ESP_OK)
    {
        Serial.println("Error sending message");
        return false;
    }
    return true;
}

// Compare two MAC addresses
bool MicroEdenComm::compareMac(const uint8_t *mac1, const uint8_t *mac2)
{
    for (int i = 0; i < 6; ++i)
    {
        if (mac1[i] != mac2[i])
        {
            return false;
        }
    }
    return true;
}

// Set callback for incoming messages
void MicroEdenComm::setMessageCallback(MessageCallback callback)
{
    message_callback = callback;
}

// Internal callback for data sent
void MicroEdenComm::onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status)
{
    Serial.print("Last Packet Send Status: ");
    Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Delivery Success" : "Delivery Fail");
}

// Internal callback for data received
void MicroEdenComm::onDataReceived(const uint8_t *mac_addr, const uint8_t *data, int len)
{
    if (!instance || !instance->message_callback)
        return;

    // Validate minimum message length (header is 5 bytes)
    const uint8_t header_len = 5;
    if (len < header_len)
    {
        Serial.print("Received message too short: ");
        Serial.println(len);
        return;
    }

    // Parse header to get payload size
    uint8_t payload_size = data[4];
    uint16_t expected_len = header_len + payload_size;

    // Validate that received length matches expected length
    if (len != expected_len)
    {
        Serial.print("Received message length mismatch - got ");
        Serial.print(len);
        Serial.print(" bytes, expected ");
        Serial.println(expected_len);
        return;
    }

    // Validate payload size doesn't exceed buffer
    if (payload_size > MAX_MESSAGE_SIZE - header_len)
    {
        Serial.print("Payload size too large: ");
        Serial.println(payload_size);
        return;
    }

    // Reconstruct message from received data
    MEMessage message;
    message.version = data[0];
    message.sender = data[1];
    message.domain = data[2];
    message.type = data[3];
    message.size = payload_size;
    if (payload_size > 0)
    {
        memcpy(message.payload, data + header_len, payload_size);
    }

    // Validate message version
    if (message.version != MICROEDENLIB_VERSION)
    {
        Serial.print("WARNING: Message version mismatch - received v");
        Serial.print(message.version);
        Serial.print(", expected v");
        Serial.println(MICROEDENLIB_VERSION);
        // Still process the message but log the warning
    }

    Serial.print("Received message from: ");
    instance->printMacAddress(mac_addr);
    Serial.print("Message Domain: ");
    Serial.println(message.domain);
    Serial.print("Message Type: ");
    Serial.println(message.type);
    Serial.print("Payload Size: ");
    Serial.println(message.size);

    if (instance && instance->message_callback)
    {
        instance->message_callback(mac_addr, &message);
    }
}