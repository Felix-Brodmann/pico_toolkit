/**
 * @file mqtt_encoder.hpp
 * @brief Defines the MqttEncoder class for encoding MQTT messages into byte streams.
 * @author Felix Brodmann
 * @date 2026-05-03
 * @version 1.0.0
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <tuple>
#include <vector>

#include "error.hpp"
#include "mqtt_message.hpp"

/**
 * @brief Encodes MQTT 3.1.1 messages into complete wire packets.
 * @ingroup pico_mqtt
 */
class MqttEncoder
{
private:
    static void write_u8(std::vector<std::byte> &out, uint8_t value);
    static void write_u16(std::vector<std::byte> &out, uint16_t value);
    static void write_string(std::vector<std::byte> &out, const std::string &value);
    static void write_binary(std::vector<std::byte> &out, std::span<const std::byte> value);
    static void write_remaining_length(std::vector<std::byte> &out, uint32_t value);

    static std::tuple<MqttEncodedPacket, std::optional<Error>> make_packet(MqttMessageType type, uint8_t flags, const std::vector<std::byte> &body);

    static std::optional<Error> validate_packet_identifier(uint16_t packet_identifier);

public:
    /**
     * @brief Encodes a CONNECT control packet.
     * @param msg The message fields to encode.
     * @return A tuple containing the encoded packet and an optional error.
     */
    [[nodiscard]]
    static std::tuple<MqttEncodedPacket, std::optional<Error>> encode_connect(const MqttConnectMessage &msg);

    /**
     * @brief Encodes a CONNACK control packet.
     * @param msg The message fields to encode.
     * @return A tuple containing the encoded packet and an optional error.
     */
    [[nodiscard]]
    static std::tuple<MqttEncodedPacket, std::optional<Error>> encode_connack(const MqttConnackMessage &msg);

    /**
     * @brief Encodes a PUBLISH control packet.
     * @param msg The message fields to encode.
     * @return A tuple containing the encoded packet and an optional error.
     */
    [[nodiscard]]
    static std::tuple<MqttEncodedPacket, std::optional<Error>> encode_publish(const MqttPublishMessage &msg);

    /**
     * @brief Encodes a PUBACK control packet.
     * @param msg The message fields to encode.
     * @return A tuple containing the encoded packet and an optional error.
     */
    [[nodiscard]]
    static std::tuple<MqttEncodedPacket, std::optional<Error>> encode_puback(const MqttPubackMessage &msg);

    /**
     * @brief Encodes a PUBREC control packet.
     * @param msg The message fields to encode.
     * @return A tuple containing the encoded packet and an optional error.
     */
    [[nodiscard]]
    static std::tuple<MqttEncodedPacket, std::optional<Error>> encode_pubrec(const MqttPubrecMessage &msg);

    /**
     * @brief Encodes a PUBREL control packet.
     * @param msg The message fields to encode.
     * @return A tuple containing the encoded packet and an optional error.
     */
    [[nodiscard]]
    static std::tuple<MqttEncodedPacket, std::optional<Error>> encode_pubrel(const MqttPubrelMessage &msg);

    /**
     * @brief Encodes a PUBCOMP control packet.
     * @param msg The message fields to encode.
     * @return A tuple containing the encoded packet and an optional error.
     */
    [[nodiscard]]
    static std::tuple<MqttEncodedPacket, std::optional<Error>> encode_pubcomp(const MqttPubcompMessage &msg);

    /**
     * @brief Encodes a SUBSCRIBE control packet.
     * @param msg The message fields to encode.
     * @return A tuple containing the encoded packet and an optional error.
     */
    [[nodiscard]]
    static std::tuple<MqttEncodedPacket, std::optional<Error>> encode_subscribe(const MqttSubscribeMessage &msg);

    /**
     * @brief Encodes a SUBACK control packet.
     * @param msg The message fields to encode.
     * @return A tuple containing the encoded packet and an optional error.
     */
    [[nodiscard]]
    static std::tuple<MqttEncodedPacket, std::optional<Error>> encode_suback(const MqttSubackMessage &msg);

    /**
     * @brief Encodes a UNSUBSCRIBE control packet.
     * @param msg The message fields to encode.
     * @return A tuple containing the encoded packet and an optional error.
     */
    [[nodiscard]]
    static std::tuple<MqttEncodedPacket, std::optional<Error>> encode_unsubscribe(const MqttUnsubscribeMessage &msg);

    /**
     * @brief Encodes a UNSUBACK control packet.
     * @param msg The message fields to encode.
     * @return A tuple containing the encoded packet and an optional error.
     */
    [[nodiscard]]
    static std::tuple<MqttEncodedPacket, std::optional<Error>> encode_unsuback(const MqttUnsubackMessage &msg);

    /**
     * @brief Encodes a PINGREQ control packet.
     * @return A tuple containing the encoded packet and an optional error.
     */
    [[nodiscard]]
    static std::tuple<MqttEncodedPacket, std::optional<Error>> encode_pingreq();

    /**
     * @brief Encodes a PINGRESP control packet.
     * @return A tuple containing the encoded packet and an optional error.
     */
    [[nodiscard]]
    static std::tuple<MqttEncodedPacket, std::optional<Error>> encode_pingresp();

    /**
     * @brief Encodes a DISCONNECT control packet.
     * @return A tuple containing the encoded packet and an optional error.
     */
    [[nodiscard]]
    static std::tuple<MqttEncodedPacket, std::optional<Error>> encode_disconnect();
};