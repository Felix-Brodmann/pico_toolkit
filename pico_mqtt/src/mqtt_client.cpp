/**
 * @file mqtt_client.cpp
 * @brief Implements the MqttClient class for managing MQTT connections and messaging.
 * @author Felix Brodmann
 * @date 2026-05-03
 * @version 1.0.0
 */

#include "mqtt_client.hpp"

MqttClient::MqttFrameInfo MqttClient::mqtt_frame_info(std::span<const std::byte> data)
{
    if (data.size() < 2)
    {
        return {};
    }

    size_t   offset           = 1;
    uint32_t multiplier       = 1;
    uint32_t remaining_length = 0;

    while (true)
    {
        if (offset >= data.size())
        {
            return {};
        }

        uint8_t encoded_byte = static_cast<uint8_t>(data[offset++]);

        remaining_length += (encoded_byte & 127) * multiplier;

        if ((encoded_byte & 128) == 0)
        {
            break;
        }

        multiplier *= 128;

        if (multiplier > 128 * 128 * 128)
        {
            return {false, 0, Error("Malformed MQTT remaining length")};
        }
    }

    size_t header_size = offset;
    size_t total_size  = header_size + remaining_length;

    if (total_size > 16 * 1024)
    {
        return {false, 0, Error("MQTT receive packet exceeds 16 KiB")};
    }

    if (data.size() < total_size)
    {
        return {};
    }

    return {true, total_size, std::nullopt};
}

uint16_t MqttClient::allocate_packet_identifier()
{
    uint16_t id = next_packet_identifier++;

    if (next_packet_identifier == 0)
    {
        next_packet_identifier = 1;
    }

    return id;
}

void MqttClient::cleanup_connection()
{
    if (conn)
    {
        conn->close();
        conn.reset();
    }

    waiting_for_pingresp = false;
    rx_buffer.clear();
    incoming_messages.clear();

    state = MqttClientState::DISCONNECTED;
}

std::optional<Error> MqttClient::process_rx_buffer()
{
    while (true)
    {
        auto info = mqtt_frame_info(rx_buffer);

        if (info.error)
        {
            cleanup_connection();
            return info.error;
        }

        if (!info.complete)
        {
            return std::nullopt;
        }

        auto packet_span = std::span<const std::byte>(rx_buffer.data(), info.total_size);

        auto [packet, packet_err] = MqttParser::parse_control_packet(packet_span);

        if (packet_err)
        {
            cleanup_connection();
            return packet_err;
        }

        auto handle_err = handle_packet(packet);
        if (handle_err)
        {
            cleanup_connection();
            return handle_err;
        }

        rx_buffer.erase(rx_buffer.begin(), rx_buffer.begin() + static_cast<std::ptrdiff_t>(info.total_size));
    }
}

std::optional<Error> MqttClient::send_encoded(const MqttEncodedPacket &packet)
{
    if (!conn)
    {
        cleanup_connection();
        return Error("MQTT client is not connected");
    }

    auto [written, error] = conn->write_all(packet.bytes.data(), packet.bytes.size());
    if (error || written != packet.bytes.size())
    {
        cleanup_connection();
        if (error)
        {
            return error;
        }
        return Error("MQTT packet could not be fully written");
    }

    last_tx = get_absolute_time();
    return std::nullopt;
}

std::optional<Error> MqttClient::handle_packet(const MqttControlPacket &packet)
{
    switch (packet.fixed_header.type)
    {
    case MqttMessageType::PUBLISH:
    {
        auto [msg, err] = MqttParser::parse_publish(packet);
        if (err)
        {
            return err;
        }

        if (msg.qos > 0)
        {
            return Error("MQTT client currently supports incoming QoS 0 only");
        }

        if (incoming_messages.size() >= 16)
        {
            return Error("MQTT receive queue is full");
        }

        incoming_messages.push_back(std::move(msg));
        return std::nullopt;
    }

    case MqttMessageType::PINGRESP:
    {
        auto [msg, err] = MqttParser::parse_pingresp(packet);
        if (err)
        {
            return err;
        }

        waiting_for_pingresp = false;
        return std::nullopt;
    }

    case MqttMessageType::SUBACK:
    {
        auto [msg, err] = MqttParser::parse_suback(packet);
        if (err)
        {
            return err;
        }

        if (msg.return_codes.empty())
        {
            return Error("MQTT SUBACK must contain at least one return code");
        }

        if (msg.return_codes[0] == MqttSubackReturnCode::FAILURE)
        {
            return Error("MQTT broker rejected subscription");
        }

        return std::nullopt;
    }

    default:
        return std::nullopt;
    }
}

std::optional<Error> MqttClient::connect(std::unique_ptr<Connection> transport, const MqttConnectMessage &connect_message, uint32_t timeout_ms)
{
    if (state != MqttClientState::DISCONNECTED)
    {
        return Error("MQTT client already has an active session");
    }
    if (!transport)
    {
        return Error("MQTT transport is null");
    }

    state              = MqttClientState::CONNECTING;
    conn               = std::move(transport);
    keep_alive_seconds = connect_message.keep_alive;
    rx_buffer.clear();

    auto [connect_packet, encode_err] = MqttEncoder::encode_connect(connect_message);
    if (encode_err)
    {
        cleanup_connection();
        return encode_err;
    }

    auto send_err = send_encoded(connect_packet);
    if (send_err)
    {
        return send_err;
    }

    std::byte buffer[256];

    absolute_time_t until = make_timeout_time_ms(timeout_ms);

    while (true)
    {
        auto [n, read_err] = conn->read_nonblocking(buffer, sizeof(buffer));
        if (read_err)
        {
            cleanup_connection();
            return read_err;
        }

        if (n > 0)
        {
            last_rx = get_absolute_time();

            rx_buffer.insert(rx_buffer.end(), buffer, buffer + static_cast<size_t>(n));

            auto info = mqtt_frame_info(rx_buffer);

            if (info.error)
            {
                cleanup_connection();
                return info.error;
            }

            if (info.complete)
            {
                auto packet_span = std::span<const std::byte>(rx_buffer.data(), info.total_size);

                auto [packet, packet_err] = MqttParser::parse_control_packet(packet_span);

                if (packet_err)
                {
                    cleanup_connection();
                    return packet_err;
                }

                if (packet.fixed_header.type != MqttMessageType::CONNACK)
                {
                    cleanup_connection();
                    return Error("MQTT expected CONNACK during connect");
                }

                auto [connack, connack_err] = MqttParser::parse_connack(packet);

                if (connack_err)
                {
                    cleanup_connection();
                    return connack_err;
                }

                rx_buffer.erase(rx_buffer.begin(), rx_buffer.begin() + static_cast<std::ptrdiff_t>(info.total_size));

                if (connack.return_code != MqttConnackReturnCode::ACCEPTED)
                {
                    cleanup_connection();
                    return Error("MQTT broker rejected connection");
                }

                auto now = get_absolute_time();
                last_rx  = now;
                last_tx  = now;

                state = MqttClientState::CONNECTED;
                return std::nullopt;
            }
        }

        if (absolute_time_diff_us(get_absolute_time(), until) <= 0)
        {
            cleanup_connection();
            return Error("MQTT CONNACK timeout");
        }

        sleep_ms(10);
    }
}

std::optional<Error> MqttClient::publish(const std::string &topic, std::span<const std::byte> payload, bool retain)
{
    if (state != MqttClientState::CONNECTED)
    {
        return Error("MQTT client is not connected");
    }

    MqttPublishMessage msg;
    msg.topic_name = topic;
    msg.qos        = 0;
    msg.retain     = retain;

    msg.payload.assign(payload.begin(), payload.end());

    auto [packet, encode_err] = MqttEncoder::encode_publish(msg);
    if (encode_err)
    {
        return encode_err;
    }

    return send_encoded(packet);
}

std::optional<Error> MqttClient::publish(const std::string &topic, const std::string &payload, bool retain)
{
    auto span = std::span<const std::byte>(reinterpret_cast<const std::byte *>(payload.data()), payload.size());

    return publish(topic, span, retain);
}

std::optional<Error> MqttClient::subscribe(const std::string &topic, uint8_t qos)
{
    if (state != MqttClientState::CONNECTED)
    {
        return Error("MQTT client is not connected");
    }

    if (qos > 0)
    {
        return Error("MQTT client currently supports subscribe QoS 0 only");
    }

    MqttSubscribeMessage msg;
    msg.packet_identifier = allocate_packet_identifier();

    MqttSubscribeTopic sub_topic;
    sub_topic.topic_filter = topic;
    sub_topic.qos          = qos;

    msg.topics.push_back(std::move(sub_topic));

    auto [packet, encode_err] = MqttEncoder::encode_subscribe(msg);
    if (encode_err)
    {
        return encode_err;
    }

    return send_encoded(packet);
}

std::optional<Error> MqttClient::poll()
{
    if (state != MqttClientState::CONNECTED)
    {
        return Error("MQTT client is not connected");
    }

    std::byte buffer[256];

    auto [n, read_err] = conn->read_nonblocking(buffer, sizeof(buffer));
    if (read_err)
    {
        cleanup_connection();
        return read_err;
    }

    if (n > 0)
    {
        last_rx = get_absolute_time();

        rx_buffer.insert(rx_buffer.end(), buffer, buffer + static_cast<size_t>(n));
    }

    if (auto error = process_rx_buffer())
    {
        return error;
    }

    if (keep_alive_seconds > 0)
    {
        auto now = get_absolute_time();

        int64_t keep_alive_us = static_cast<int64_t>(keep_alive_seconds) * 1000 * 1000;

        int64_t ping_interval_us = keep_alive_us / 2;
        int64_t timeout_us       = keep_alive_us + keep_alive_us / 2;

        int64_t since_last_tx_us = absolute_time_diff_us(last_tx, now);

        if (!waiting_for_pingresp && since_last_tx_us >= ping_interval_us)
        {
            auto [packet, err] = MqttEncoder::encode_pingreq();
            if (err)
            {
                return err;
            }

            auto send_err = send_encoded(packet);
            if (send_err)
            {
                return send_err;
            }

            waiting_for_pingresp = true;
        }

        if (waiting_for_pingresp)
        {
            now = get_absolute_time();

            int64_t since_last_rx_us = absolute_time_diff_us(last_rx, now);

            if (since_last_rx_us >= timeout_us)
            {
                cleanup_connection();
                return Error("MQTT PINGRESP timeout");
            }
        }
    }

    return std::nullopt;
}

bool MqttClient::has_message() const
{
    return !incoming_messages.empty();
}

std::tuple<MqttPublishMessage, std::optional<Error>> MqttClient::next_message()
{
    if (incoming_messages.empty())
    {
        return {MqttPublishMessage{}, Error("No MQTT message available")};
    }

    MqttPublishMessage msg = std::move(incoming_messages.front());
    incoming_messages.pop_front();

    return {std::move(msg), std::nullopt};
}

std::optional<Error> MqttClient::disconnect()
{
    if (state != MqttClientState::CONNECTED)
    {
        return std::nullopt;
    }

    auto [packet, encode_err] = MqttEncoder::encode_disconnect();
    if (encode_err)
    {
        return encode_err;
    }

    auto send_err = send_encoded(packet);

    cleanup_connection();

    return send_err;
}

bool MqttClient::is_connected() const
{
    return state == MqttClientState::CONNECTED;
}