/**
 * @file mqtt_client.hpp
 * @brief Defines the MqttClient class for managing MQTT connections and messaging.
 * @author Felix Brodmann
 * @date 2026-05-03
 * @version 1.0.0
 */

#pragma once

#include <cstring>
#include <deque>
#include <memory>
#include <optional>
#include <tuple>
#include <vector>

#include "address.hpp"
#include "connection.hpp"
#include "error.hpp"
#include "pico/time.h"

#include "mqtt_encoder.hpp"
#include "mqtt_message.hpp"
#include "mqtt_parser.hpp"

class Network;

/**
 * @brief States used by the MQTT client to track its connection.
 * @ingroup pico_mqtt
 */
enum class MqttClientState
{
    DISCONNECTED,
    CONNECTING,
    CONNECTED,
    DISCONNECTING
};

/**
 * @brief Provides an MQTT 3.1.1 client over plain TCP.
 * @ingroup pico_mqtt
 * @details The client publishes, subscribes, and receives at QoS 0. The application
 *          drives the connection by calling poll() regularly.
 */
class MqttClient
{
private:
    struct MqttFrameInfo
    {
        bool                 complete   = false;
        size_t               total_size = 0;
        std::optional<Error> error;
    };

    Network                    *network = nullptr;
    std::unique_ptr<Connection> conn;

    MqttClientState state = MqttClientState::DISCONNECTED;

    uint16_t next_packet_identifier = 1;
    uint16_t keep_alive_seconds     = 60;
    bool     waiting_for_pingresp   = false;

    absolute_time_t last_tx = nil_time;
    absolute_time_t last_rx = nil_time;

    std::vector<std::byte>         rx_buffer;
    std::deque<MqttPublishMessage> incoming_messages;

    MqttFrameInfo        mqtt_frame_info(std::span<const std::byte> data);
    uint16_t             allocate_packet_identifier();
    void                 cleanup_connection();
    std::optional<Error> process_rx_buffer();

    std::optional<Error> send_encoded(const MqttEncodedPacket &packet);
    std::optional<Error> handle_packet(const MqttControlPacket &packet);

public:
    /**
     * @brief Creates a client that uses the supplied network.
     * @param network The network instance, which must outlive the client.
     */
    explicit MqttClient(Network &network) : network(&network)
    {
    }

    /**
     * @brief Opens a TCP connection and waits for the broker to accept MQTT CONNECT.
     * @param broker The broker endpoint with a numeric IPv4 address.
     * @param connect_message The MQTT session options and optional credentials.
     * @param timeout_ms The timeout in milliseconds, applied separately to TCP dialing and waiting for CONNACK.
     * @return An error on failure, or std::nullopt on success.
     */
    [[nodiscard]]
    std::optional<Error> connect(const Address &broker, const MqttConnectMessage &connect_message, uint32_t timeout_ms = 10000);

    /** @brief Creates a client for use with an application-supplied transport. */
    MqttClient() = default;

    /**
     * @brief Starts an MQTT session on an already-open reliable byte stream.
     * @param transport The connection whose ownership is transferred to the client.
     * @param connect_message The MQTT session options and optional credentials.
     * @param timeout_ms The timeout in milliseconds for waiting for CONNACK.
     * @return An error on failure, or std::nullopt on success.
     */
    [[nodiscard]]
    std::optional<Error> connect(std::unique_ptr<Connection> transport, const MqttConnectMessage &connect_message, uint32_t timeout_ms = 10000);

    /**
     * @brief Publishes a message at QoS 0.
     * @param topic The MQTT topic name.
     * @param payload The message bytes.
     * @param retain Whether the broker should retain the message.
     * @return An error on failure, or std::nullopt on success.
     */
    [[nodiscard]]
    std::optional<Error> publish(const std::string &topic, std::span<const std::byte> payload, bool retain = false);

    /**
     * @brief Publishes a message at QoS 0.
     * @param topic The MQTT topic name.
     * @param payload The string contents to send as message bytes.
     * @param retain Whether the broker should retain the message.
     * @return An error on failure, or std::nullopt on success.
     */
    [[nodiscard]]
    std::optional<Error> publish(const std::string &topic, const std::string &payload, bool retain = false);

    /**
     * @brief Sends a subscription request. Call poll() to process the broker response.
     * @param topic The MQTT topic filter.
     * @param qos The requested QoS. The client supports QoS 0.
     * @return An error on failure, or std::nullopt on success.
     */
    [[nodiscard]]
    std::optional<Error> subscribe(const std::string &topic, uint8_t qos = 0);

    /**
     * @brief Reads incoming packets, queues messages, and services keep-alive.
     * @details Call regularly while connected. Subscription rejection is reported here.
     * @return An error on failure, or std::nullopt on success.
     */
    [[nodiscard]]
    std::optional<Error> poll();

    /**
     * @brief Checks whether a received message is queued.
     * @return True if next_message() can retrieve a message.
     */
    bool has_message() const;

    /**
     * @brief Removes and returns the oldest queued message.
     * @return A tuple containing the message and an optional error if the queue is empty.
     */
    [[nodiscard]]
    std::tuple<MqttPublishMessage, std::optional<Error>> next_message();

    /**
     * @brief Sends MQTT DISCONNECT and closes the active connection.
     * @return An error on failure, or std::nullopt on success.
     */
    [[nodiscard]]
    std::optional<Error> disconnect();

    /**
     * @brief Checks whether the client is in the connected state.
     * @return True if the client is in the connected state.
     */
    bool is_connected() const;
};