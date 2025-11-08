/**
 * Protocol and data structure unit tests
 *
 * These tests validate the MicroEden communication protocol
 * without requiring hardware. Can run in native environment.
 *
 * To run: pio test -e native
 */

#include <unity.h>
#include <stdint.h>
#include <string.h>

// Define constants needed for testing
#ifndef MAX_MESSAGE_SIZE
#define MAX_MESSAGE_SIZE 256
#endif

#ifndef MICROEDENLIB_VERSION
#define MICROEDENLIB_VERSION 1
#endif

// Replicate message structure for testing
struct MEMessage
{
    uint8_t version;
    uint8_t sender;
    uint8_t domain;
    uint8_t type;
    uint8_t size;
    uint8_t payload[MAX_MESSAGE_SIZE - 5];
};

// Message domains
namespace MEDomain {
    enum : uint8_t {
        System = 0,
        Schedule = 1,
        Light = 2,
        Cooling = 3,
        AirFlow = 4
    };
}

// System message types
namespace MESystemType {
    enum : uint8_t {
        Heartbeat = 0,
        Ack = 1,
        StatusRequest = 2,
        StatusResponse = 3
    };
}

// Overwrite types
namespace MEOverwriteType {
    enum : uint8_t {
        Clear = 0,
        On = 1,
        Off = 2
    };
}

void setUp(void) {
    // Set up runs before each test
}

void tearDown(void) {
    // Tear down runs after each test
}

/**
 * Test: MEMessage structure size is exactly 256 bytes
 */
void test_message_size(void) {
    TEST_ASSERT_EQUAL(256, sizeof(MEMessage));
    TEST_ASSERT_EQUAL(MAX_MESSAGE_SIZE, sizeof(MEMessage));
}

/**
 * Test: Message header is 5 bytes
 */
void test_message_header_size(void) {
    MEMessage msg;
    size_t header_size = offsetof(MEMessage, payload);
    TEST_ASSERT_EQUAL(5, header_size);
}

/**
 * Test: Payload can hold 251 bytes
 */
void test_payload_size(void) {
    TEST_ASSERT_EQUAL(251, MAX_MESSAGE_SIZE - 5);
}

/**
 * Test: Message packing and unpacking
 */
void test_message_packing(void) {
    MEMessage msg;
    msg.version = MICROEDENLIB_VERSION;
    msg.sender = 2;  // InputController
    msg.domain = MEDomain::Schedule;
    msg.type = 0;    // Start
    msg.size = 5;

    // Pack some data
    msg.payload[0] = 1;
    msg.payload[1] = 2;
    msg.payload[2] = 3;
    msg.payload[3] = 4;
    msg.payload[4] = 5;

    // Create wire format
    uint8_t buffer[256];
    buffer[0] = msg.version;
    buffer[1] = msg.sender;
    buffer[2] = msg.domain;
    buffer[3] = msg.type;
    buffer[4] = msg.size;
    memcpy(buffer + 5, msg.payload, msg.size);

    // Calculate wire length
    uint16_t wire_length = 5 + msg.size;
    TEST_ASSERT_EQUAL(10, wire_length);

    // Unpack
    MEMessage unpacked;
    unpacked.version = buffer[0];
    unpacked.sender = buffer[1];
    unpacked.domain = buffer[2];
    unpacked.type = buffer[3];
    unpacked.size = buffer[4];
    memcpy(unpacked.payload, buffer + 5, unpacked.size);

    // Verify
    TEST_ASSERT_EQUAL(msg.version, unpacked.version);
    TEST_ASSERT_EQUAL(msg.sender, unpacked.sender);
    TEST_ASSERT_EQUAL(msg.domain, unpacked.domain);
    TEST_ASSERT_EQUAL(msg.type, unpacked.type);
    TEST_ASSERT_EQUAL(msg.size, unpacked.size);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(msg.payload, unpacked.payload, msg.size);
}

/**
 * Test: Message length validation
 */
void test_message_length_validation(void) {
    const uint8_t header_len = 5;

    // Test valid lengths
    uint8_t payload_size_0 = 0;
    uint16_t length_0 = header_len + payload_size_0;
    TEST_ASSERT_EQUAL(5, length_0);
    TEST_ASSERT_TRUE(length_0 >= header_len);
    TEST_ASSERT_TRUE(length_0 <= 250);

    uint8_t payload_size_20 = 20;
    uint16_t length_20 = header_len + payload_size_20;
    TEST_ASSERT_EQUAL(25, length_20);
    TEST_ASSERT_TRUE(length_20 >= header_len);
    TEST_ASSERT_TRUE(length_20 <= 250);

    // Test maximum valid payload
    uint8_t payload_size_max = MAX_MESSAGE_SIZE - header_len;
    TEST_ASSERT_EQUAL(251, payload_size_max);
    uint16_t length_max = header_len + payload_size_max;
    TEST_ASSERT_EQUAL(256, length_max);
}

/**
 * Test: Heartbeat message payload indices
 */
void test_heartbeat_payload(void) {
    MEMessage msg;
    msg.domain = MEDomain::System;
    msg.type = MESystemType::Heartbeat;
    msg.size = 20;  // Heartbeat has 20 bytes of payload

    // Simulate heartbeat data
    msg.payload[0] = 1;      // ScheduleRunning
    msg.payload[1] = 2;      // Stage
    msg.payload[2] = 50;     // StageProgress
    msg.payload[3] = 100;    // StageDuration
    msg.payload[4] = 75;     // TotalProgress
    msg.payload[5] = 150;    // TotalDuration

    // Temperature 25.5°C = 255 (in 0.1°C units)
    uint16_t temp_x10 = 255;
    msg.payload[6] = temp_x10 & 0xFF;        // Low byte
    msg.payload[7] = (temp_x10 >> 8) & 0xFF; // High byte

    // Humidity 65.0% = 650 (in 0.1% units)
    uint16_t humid_x10 = 650;
    msg.payload[8] = humid_x10 & 0xFF;
    msg.payload[9] = (humid_x10 >> 8) & 0xFF;

    // CO2 800ppm
    uint16_t co2 = 800;
    msg.payload[10] = co2 & 0xFF;
    msg.payload[11] = (co2 >> 8) & 0xFF;

    msg.payload[12] = 1;     // LightState (on)
    msg.payload[13] = 75;    // CoolingSpeed
    msg.payload[14] = 50;    // AirflowSpeed
    msg.payload[15] = 0;     // LightOverwrite (Clear)
    msg.payload[16] = 0;     // CoolingOverwrite (Clear)
    msg.payload[17] = 0;     // AirflowOverwrite (Clear)
    msg.payload[18] = 0;     // CoolingLevelOverwrite
    msg.payload[19] = 0;     // AirflowLevelOverwrite

    // Verify we can decode
    uint8_t running = msg.payload[0];
    TEST_ASSERT_EQUAL(1, running);

    uint8_t stage = msg.payload[1];
    TEST_ASSERT_EQUAL(2, stage);

    uint16_t temp_read = (uint16_t)msg.payload[6] | ((uint16_t)msg.payload[7] << 8);
    TEST_ASSERT_EQUAL(255, temp_read);
    uint8_t temp_celsius = temp_read / 10;
    TEST_ASSERT_EQUAL(25, temp_celsius);

    uint16_t co2_read = (uint16_t)msg.payload[10] | ((uint16_t)msg.payload[11] << 8);
    TEST_ASSERT_EQUAL(800, co2_read);
}

/**
 * Test: Overwrite type values
 */
void test_overwrite_types(void) {
    TEST_ASSERT_EQUAL(0, MEOverwriteType::Clear);
    TEST_ASSERT_EQUAL(1, MEOverwriteType::On);
    TEST_ASSERT_EQUAL(2, MEOverwriteType::Off);
}

/**
 * Test: Domain and type enums
 */
void test_domain_enums(void) {
    TEST_ASSERT_EQUAL(0, MEDomain::System);
    TEST_ASSERT_EQUAL(1, MEDomain::Schedule);
    TEST_ASSERT_EQUAL(2, MEDomain::Light);
    TEST_ASSERT_EQUAL(3, MEDomain::Cooling);
    TEST_ASSERT_EQUAL(4, MEDomain::AirFlow);
}

/**
 * Test: Wire format endianness for multi-byte values
 */
void test_endianness(void) {
    // Test little-endian encoding (ESP32 is little-endian)
    uint16_t value = 0x1234;
    uint8_t buffer[2];

    // Encode
    buffer[0] = value & 0xFF;          // Low byte = 0x34
    buffer[1] = (value >> 8) & 0xFF;   // High byte = 0x12

    TEST_ASSERT_EQUAL(0x34, buffer[0]);
    TEST_ASSERT_EQUAL(0x12, buffer[1]);

    // Decode
    uint16_t decoded = (uint16_t)buffer[0] | ((uint16_t)buffer[1] << 8);
    TEST_ASSERT_EQUAL(0x1234, decoded);
    TEST_ASSERT_EQUAL(value, decoded);
}

/**
 * Main test runner
 */
int main(int argc, char **argv) {
    UNITY_BEGIN();

    RUN_TEST(test_message_size);
    RUN_TEST(test_message_header_size);
    RUN_TEST(test_payload_size);
    RUN_TEST(test_message_packing);
    RUN_TEST(test_message_length_validation);
    RUN_TEST(test_heartbeat_payload);
    RUN_TEST(test_overwrite_types);
    RUN_TEST(test_domain_enums);
    RUN_TEST(test_endianness);

    return UNITY_END();
}
