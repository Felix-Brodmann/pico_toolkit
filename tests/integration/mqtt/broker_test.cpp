#include <cstdio>
#include <cstring>
#include <string>

#include "mqtt_client.hpp"
#include "mqtt_test_config.hpp"
#include "network.hpp"
#include "pico/stdlib.h"

int run_broker_test()
{
    Network network;
    if (auto error = network.initialize())
    {
        std::printf("FAIL: init: %s\n", error->message.c_str());
        return 1;
    }
    if (auto error = network.connect_to_wifi_station(wifi_ssid, wifi_password))
    {
        std::printf("FAIL: Wi-Fi: %s\n", error->message.c_str());
        return 1;
    }

    MqttClient         client(network);
    MqttConnectMessage options{};
    options.client_id  = client_id;
    options.keep_alive = 10;
    if (auto error = client.connect({"tcp", broker_ipv4, 1883}, options))
    {
        std::printf("FAIL: connect: %s\n", error->message.c_str());
        return 1;
    }

    const std::string topic   = std::string("pico-toolkit/tests/") + client_id;
    const std::string payload = "broker round trip";
    if (auto error = client.subscribe(topic))
    {
        std::printf("FAIL: subscribe: %s\n", error->message.c_str());
        return 1;
    }
    if (auto error = client.publish(topic, payload))
    {
        std::printf("FAIL: publish: %s\n", error->message.c_str());
        return 1;
    }

    const auto deadline = make_timeout_time_ms(5000);
    while (!time_reached(deadline))
    {
        if (auto error = client.poll())
        {
            std::printf("FAIL: poll: %s\n", error->message.c_str());
            return 1;
        }
        while (client.has_message())
        {
            auto [message, error] = client.next_message();
            if (error)
            {
                std::printf("FAIL: receive: %s\n", error->message.c_str());
                return 1;
            }
            if (message.topic_name == topic && message.payload.size() == payload.size() &&
                std::memcmp(message.payload.data(), payload.data(), payload.size()) == 0)
            {
                if (auto disconnect_error = client.disconnect())
                {
                    std::printf("FAIL: disconnect: %s\n", disconnect_error->message.c_str());
                    return 1;
                }
                std::puts("PASS: MQTT broker round trip");
                return 0;
            }
        }
        sleep_ms(10);
    }

    std::puts("FAIL: broker round trip timed out");
    return 1;
}

int main()
{
    stdio_init_all();
    sleep_ms(5000);
    run_broker_test();
    while (true)
    {
        sleep_ms(1000);
    }
}
