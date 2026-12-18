#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "mqtt_encoder.hpp"
#include <doctest/doctest.h>

TEST_CASE("PINGREQ has the MQTT wire representation")
{
    const auto [packet, error] = MqttEncoder::encode_pingreq();
    const std::vector<std::byte> expected{std::byte{0xc0}, std::byte{0}};
    REQUIRE_FALSE(error.has_value());
    CHECK(packet.bytes == expected);
}

TEST_CASE("PUBLISH requires a topic and a packet identifier at QoS 1")
{
    MqttPublishMessage message{};
    CHECK(std::get<1>(MqttEncoder::encode_publish(message)).has_value());

    message.topic_name = "test/topic";
    message.qos        = 1;
    CHECK(std::get<1>(MqttEncoder::encode_publish(message)).has_value());
}
