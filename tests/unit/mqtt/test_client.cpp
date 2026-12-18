#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "mqtt_client.hpp"
#include <algorithm>
#include <doctest/doctest.h>

namespace
{
    class FakeConnection final : public Connection
    {
    public:
        // CONNACK followed by a QoS 0 PUBLISH of "ok" to "x".
        std::vector<std::byte> received{std::byte{0x20}, std::byte{0x02}, std::byte{0x00}, std::byte{0x00}, std::byte{0x30}, std::byte{0x05},
                                        std::byte{0x00}, std::byte{0x01}, std::byte{'x'},  std::byte{'o'},  std::byte{'k'}};
        std::vector<std::byte> sent;

        std::tuple<int, std::optional<Error>> read(std::byte *data, size_t size) override
        {
            return read_nonblocking(data, size);
        }

        std::tuple<int, std::optional<Error>> read_nonblocking(std::byte *data, size_t size) override
        {
            const auto count = std::min(size, received.size());
            std::copy_n(received.begin(), count, data);
            received.erase(received.begin(), received.begin() + count);
            return {static_cast<int>(count), std::nullopt};
        }

        std::tuple<size_t, std::optional<Error>> write(const std::byte *data, size_t size) override
        {
            sent.insert(sent.end(), data, data + size);
            return {size, std::nullopt};
        }

        std::optional<Error> close() override
        {
            return std::nullopt;
        }
        Address local_address() const override
        {
            return {};
        }
        Address remote_address() const override
        {
            return {};
        }
        std::optional<Error> set_deadline(uint32_t) override
        {
            return std::nullopt;
        }
        std::optional<Error> set_read_deadline(uint32_t) override
        {
            return std::nullopt;
        }
        std::optional<Error> set_write_deadline(uint32_t) override
        {
            return std::nullopt;
        }
    };
}  // namespace

TEST_CASE("MQTT processes a PUBLISH received together with CONNACK")
{
    MqttClient         client;
    MqttConnectMessage options{};
    options.client_id = "host-test";
    auto  transport   = std::make_unique<FakeConnection>();
    auto *connection  = transport.get();

    REQUIRE_FALSE(client.connect(std::move(transport), options).has_value());
    REQUIRE_FALSE(connection->sent.empty());
    CHECK(connection->sent.front() == std::byte{0x10});
    CHECK(connection->received.empty());
    REQUIRE_FALSE(client.poll().has_value());
    REQUIRE(client.has_message());

    const auto [message, error] = client.next_message();
    const std::vector<std::byte> expected{std::byte{'o'}, std::byte{'k'}};
    REQUIRE_FALSE(error.has_value());
    CHECK(message.topic_name == "x");
    CHECK(message.payload == expected);
}

TEST_CASE("MQTT closes the session when an incoming packet exceeds the frame limit")
{
    MqttClient         client;
    MqttConnectMessage options{};
    options.client_id = "host-test";
    auto transport    = std::make_unique<FakeConnection>();
    // Keep CONNACK, then declare a PUBLISH body of 16 KiB.
    transport->received.resize(4);
    transport->received.insert(transport->received.end(), {std::byte{0x30}, std::byte{0x80}, std::byte{0x80}, std::byte{0x01}});

    REQUIRE_FALSE(client.connect(std::move(transport), options).has_value());
    const auto error = client.poll();
    REQUIRE(error.has_value());
    CHECK(error->message == "MQTT receive packet exceeds 16 KiB");
    CHECK_FALSE(client.is_connected());
}
