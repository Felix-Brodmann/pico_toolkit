#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "mqtt_encoder.hpp"
#include "mqtt_parser.hpp"
#include <array>
#include <doctest/doctest.h>

TEST_CASE("Parser rejects truncated packets and invalid fixed header flags")
{
    const std::array truncated{std::byte{0x30}, std::byte{0x80}};
    const std::array missing_body{std::byte{0x30}, std::byte{0x01}};
    const std::array invalid_flags{std::byte{0xc1}, std::byte{0x00}};
    CHECK(std::get<1>(MqttParser::parse_control_packet(truncated)).has_value());
    CHECK(std::get<1>(MqttParser::parse_control_packet(missing_body)).has_value());
    CHECK(std::get<1>(MqttParser::parse_control_packet(invalid_flags)).has_value());
}

TEST_CASE("PUBLISH round trip preserves data across the Remaining Length boundary")
{
    for (const size_t payload_size : {124u, 125u})
    {
        MqttPublishMessage message{};
        message.topic_name = "x";
        message.payload.assign(payload_size, std::byte{0x42});
        auto [encoded, encode_error] = MqttEncoder::encode_publish(message);
        REQUIRE_FALSE(encode_error.has_value());
        const auto [packet, frame_error] = MqttParser::parse_control_packet(encoded.bytes);
        REQUIRE_FALSE(frame_error.has_value());
        CHECK(packet.fixed_header.remaining_length == payload_size + 3);

        const auto [decoded, decode_error] = MqttParser::parse_publish(packet);
        REQUIRE_FALSE(decode_error.has_value());
        encoded.bytes.back() = std::byte{0};
        CHECK(decoded.topic_name == message.topic_name);
        CHECK(decoded.payload == message.payload);
    }
}
