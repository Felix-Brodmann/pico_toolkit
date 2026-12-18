#include "mqtt_client.hpp"
#include "network.hpp"

std::optional<Error> MqttClient::connect(const Address &broker, const MqttConnectMessage &connect_message, uint32_t timeout_ms)
{
    if (state != MqttClientState::DISCONNECTED)
    {
        return Error("MQTT client already has an active session");
    }
    if (network == nullptr)
    {
        return Error("MQTT client has no network for dialing");
    }

    auto [transport, error] = network->dial_tcp(broker, timeout_ms);
    if (error)
    {
        return error;
    }
    return connect(std::move(transport), connect_message, timeout_ms);
}
