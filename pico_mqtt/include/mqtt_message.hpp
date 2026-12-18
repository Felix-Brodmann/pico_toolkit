/**
 * @file mqtt_message.hpp
 * @brief Defines the MQTT message structures for representing MQTT control packets and their contents.
 * @author Felix Brodmann
 * @date 2026-05-03
 * @version 1.0.0
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

/**
 * @brief MQTT 3.1.1 control packet type codes.
 * @ingroup pico_mqtt
 */
enum class MqttMessageType : uint8_t
{
    CONNECT     = 0x1,
    CONNACK     = 0x2,
    PUBLISH     = 0x3,
    PUBACK      = 0x4,
    PUBREC      = 0x5,
    PUBREL      = 0x6,
    PUBCOMP     = 0x7,
    SUBSCRIBE   = 0x8,
    SUBACK      = 0x9,
    UNSUBSCRIBE = 0xA,
    UNSUBACK    = 0xB,
    PINGREQ     = 0xC,
    PINGRESP    = 0xD,
    DISCONNECT  = 0xE
};

/**
 * @brief Decoded fixed header of an MQTT packet.
 * @ingroup pico_mqtt
 */
struct MqttFixedHeader
{
    MqttMessageType type;                  ///< Control packet type.
    uint8_t         flags            = 0;  ///< Packet-type-specific fixed header flags.
    uint32_t        remaining_length = 0;  ///< Length of the variable header and payload in bytes.
};

/**
 * @brief Decoded header and borrowed view of the packet body.
 * @ingroup pico_mqtt
 */
struct MqttControlPacket
{
    MqttFixedHeader fixed_header;  ///< Decoded fixed header.

    std::span<const std::byte> body;  ///< View of the variable header and payload. The input buffer must outlive the view.
};

/**
 * @brief An encoded MQTT packet that owns its wire bytes.
 * @ingroup pico_mqtt
 */
struct MqttEncodedPacket
{
    std::vector<std::byte> bytes;  ///< Complete wire packet, including the fixed header.
};

/**********************
 *****Mqtt Connect*****
 **********************/

/**
 * @brief Message the broker publishes when the client disconnects unexpectedly.
 * @ingroup pico_mqtt
 */
struct MqttWillMessage
{
    std::string topic;           ///< Topic on which the broker publishes the will.
    std::string message;         ///< Will payload bytes.
    uint8_t     qos    = 0;      ///< Quality of service level.
    bool        retain = false;  ///< Whether the broker should retain the message.
};

/**
 * @brief Session options and credentials carried in CONNECT.
 * @ingroup pico_mqtt
 */
struct MqttConnectMessage
{
    bool        clean_session = true;  ///< Whether to start a clean session.
    uint16_t    keep_alive    = 0;     ///< Keep-alive interval in seconds. Zero disables keep-alive.
    std::string client_id;             ///< Client identifier sent to the broker.

    std::optional<MqttWillMessage> will;      ///< Optional last will.
    std::optional<std::string>     username;  ///< Optional broker username.
    std::optional<std::string>     password;  ///< Optional broker password. Requires a username.
};

/**********************
 *****Mqtt Connack*****
 **********************/

/**
 * @brief Connection results returned by the broker.
 * @ingroup pico_mqtt
 */
enum class MqttConnackReturnCode : uint8_t
{
    ACCEPTED                      = 0,
    UNACCEPTABLE_PROTOCOL_VERSION = 1,
    IDENTIFIER_REJECTED           = 2,
    SERVER_UNAVAILABLE            = 3,
    BAD_USERNAME_OR_PASSWORD      = 4,
    NOT_AUTHORIZED                = 5
};

/**
 * @brief Broker response to a CONNECT request.
 * @ingroup pico_mqtt
 */
struct MqttConnackMessage
{
    bool                  session_present = false;                            ///< Whether the broker resumed an existing session.
    MqttConnackReturnCode return_code     = MqttConnackReturnCode::ACCEPTED;  ///< Broker result for the connection request.
};

/**********************
 *****Mqtt Publish*****
 **********************/

/**
 * @brief Application message carried in PUBLISH.
 * @ingroup pico_mqtt
 */
struct MqttPublishMessage
{
    bool    dup    = false;  ///< Whether this PUBLISH is a retransmission.
    uint8_t qos    = 0;      ///< Quality of service level.
    bool    retain = false;  ///< Whether the broker should retain the message.

    std::string             topic_name;         ///< Topic on which the message was published.
    std::optional<uint16_t> packet_identifier;  ///< Packet identifier, present for QoS 1 and QoS 2.
    std::vector<std::byte>  payload;            ///< Owned application payload bytes.
};

/**********************
 ******Mqtt Puback*****
 **********************/

/**
 * @brief Acknowledgement of a QoS 1 PUBLISH.
 * @ingroup pico_mqtt
 */
struct MqttPubackMessage
{
    uint16_t packet_identifier;  ///< Packet identifier.
};

/**********************
 ******Mqtt Pubrec*****
 **********************/

/**
 * @brief Receipt acknowledgement for a QoS 2 PUBLISH.
 * @ingroup pico_mqtt
 */
struct MqttPubrecMessage
{
    uint16_t packet_identifier;  ///< Packet identifier.
};

/**********************
 ******Mqtt Pubrel*****
 **********************/

/**
 * @brief Release of a QoS 2 message after PUBREC.
 * @ingroup pico_mqtt
 */
struct MqttPubrelMessage
{
    uint16_t packet_identifier;  ///< Packet identifier.
};

/**********************
 ******Mqtt Pubcomp****
 **********************/

/**
 * @brief Completion acknowledgement for a QoS 2 message.
 * @ingroup pico_mqtt
 */
struct MqttPubcompMessage
{
    uint16_t packet_identifier;  ///< Packet identifier.
};

/**********************
 *****Mqtt Subscribe***
 **********************/

/**
 * @brief Topic filter and requested QoS in a subscription.
 * @ingroup pico_mqtt
 */
struct MqttSubscribeTopic
{
    std::string topic_filter;  ///< Topic filter to subscribe to.
    uint8_t     qos = 0;       ///< Quality of service level.
};

/**
 * @brief Request to subscribe to one or more topic filters.
 * @ingroup pico_mqtt
 */
struct MqttSubscribeMessage
{
    uint16_t                        packet_identifier;  ///< Packet identifier.
    std::vector<MqttSubscribeTopic> topics;             ///< Requested subscriptions in wire order.
};

/**********************
 ******Mqtt Suback*****
 **********************/

/**
 * @brief Granted QoS or failure for a subscription filter.
 * @ingroup pico_mqtt
 */
enum class MqttSubackReturnCode : uint8_t
{
    SUCCESS_QOS_0 = 0x00,
    SUCCESS_QOS_1 = 0x01,
    SUCCESS_QOS_2 = 0x02,
    FAILURE       = 0x80
};

/**
 * @brief Acknowledgement of a SUBSCRIBE request.
 * @ingroup pico_mqtt
 */
struct MqttSubackMessage
{
    uint16_t                          packet_identifier;  ///< Packet identifier.
    std::vector<MqttSubackReturnCode> return_codes;       ///< Broker results in the order of the requested subscriptions.
};

/**********************
 ***Mqtt Unsubscribe***
 **********************/

/**
 * @brief Request to remove one or more subscriptions.
 * @ingroup pico_mqtt
 */
struct MqttUnsubscribeMessage
{
    uint16_t                 packet_identifier;  ///< Packet identifier.
    std::vector<std::string> topic_filters;      ///< Topic filters to unsubscribe from.
};

/**********************
 ***Mqtt Unsuback******
 **********************/

/**
 * @brief Acknowledgement of an UNSUBSCRIBE request.
 * @ingroup pico_mqtt
 */
struct MqttUnsubackMessage
{
    uint16_t packet_identifier;  ///< Packet identifier.
};

/**********************
 ******Mqtt Pingreq****
 **********************/

/**
 * @brief Keep-alive request with an empty body.
 * @ingroup pico_mqtt
 */
struct MqttPingreqMessage
{
};

/**********************
 ******Mqtt Pingresp***
 **********************/

/**
 * @brief Response to a keep-alive request with an empty body.
 * @ingroup pico_mqtt
 */
struct MqttPingrespMessage
{
};

/**********************
 *****Mqtt Disconnect**
 **********************/

/**
 * @brief Notice of a graceful client disconnect with an empty body.
 * @ingroup pico_mqtt
 */
struct MqttDisconnectMessage
{
};