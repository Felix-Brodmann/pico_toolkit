# Pico Toolkit

Pico Toolkit is a collection of C++ libraries for Raspberry Pi Pico projects. On
the Pico W, you can join Wi-Fi, open TCP or UDP connections, and exchange MQTT
messages from a regular firmware loop. Each module has its own CMake target, so
your application can link only the functionality it needs.

> **Build status.** Both demos depend on a fix to the return type of
> [`TcpConnection::write()`](pico_net/src/tcp_connection.cpp#L150). The MQTT demo
> also depends on fixes to the [parser](pico_mqtt/src/mqtt_parser.cpp#L11) and
> explicit initialization of empty result values in MQTT error returns for
> Arm GCC 14.2.1.

| CMake target | Use it for | Toolkit dependencies |
| --- | --- | --- |
| [`pico_core`](pico_core) | Shared `Error` type for explicit error handling | — |
| [`pico_net`](pico_net) | Wi-Fi station and access point, TCP and UDP clients and listeners, DHCP and local DNS | `pico_core` |
| [`pico_mqtt`](pico_mqtt) | MQTT 3.1.1 client, packet encoder and parser | `pico_net`, `pico_core` |

## Quick start on Pico W

You need a Raspberry Pi Pico W, the Pico C/C++ SDK with its submodules, CMake,
and an Arm cross-compiler. Use C++20 with a standard library that provides
`std::span` to build MQTT. The examples below use C++20 for both targets.
See the [Raspberry Pi C/C++ SDK setup guide](https://www.raspberrypi.com/documentation/microcontrollers/c_sdk.html).

From the root of your firmware project, with `PICO_SDK_PATH` set to your SDK
directory:

```sh
git clone https://github.com/Felix-Brodmann/pico_toolkit.git lib/pico_toolkit
cp "${PICO_SDK_PATH}/external/pico_sdk_import.cmake" .
```

Add the module directories in dependency order after `pico_sdk_init()`. For a
new firmware project, use this `CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.13)
include(pico_sdk_import.cmake)

project(pico_toolkit_demo LANGUAGES C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
pico_sdk_init()

add_subdirectory(lib/pico_toolkit/pico_core)
add_subdirectory(lib/pico_toolkit/pico_net)

add_executable(pico_toolkit_demo main.cpp)
target_link_libraries(pico_toolkit_demo PRIVATE pico_net)
pico_enable_stdio_usb(pico_toolkit_demo 1)
pico_enable_stdio_uart(pico_toolkit_demo 0)
pico_add_extra_outputs(pico_toolkit_demo)
```

### Send a TCP message

On a computer on the same local network, start a TCP listener on port
`12345` (for example, `nc -l 12345`). Save the code below as `main.cpp`, then
set the Wi-Fi credentials and replace `192.168.1.100` with that computer's IPv4
address.

```cpp
#include <cstddef>
#include <cstdio>

#include "pico/stdlib.h"
#include "network.hpp"

int main()
{
    stdio_init_all();

    Network network;
    if (auto error = network.initialize())
    {
        std::printf("Network init failed: %s\n", error->message.c_str());
        return 1;
    }
    if (auto error = network.connect_to_wifi_station("YOUR_SSID", "YOUR_PASSWORD"))
    {
        std::printf("Wi-Fi connection failed: %s\n", error->message.c_str());
        return 1;
    }

    auto [connection, dial_error] = network.dial_tcp({"tcp", "192.168.1.100", 12345});
    if (dial_error)
    {
        std::printf("TCP connection failed: %s\n", dial_error->message.c_str());
        return 1;
    }

    constexpr char message[] = "Hello from Pico W!\n";
    auto [written, write_error] =
        connection->write(reinterpret_cast<const std::byte *>(message), sizeof(message) - 1);
    if (write_error)
    {
        std::printf("TCP write failed: %s\n", write_error->message.c_str());
        return 1;
    }
    if (written != sizeof(message) - 1)
    {
        std::printf("TCP write queued only %zu bytes\n", written);
        return 1;
    }

    if (auto error = connection->set_read_deadline(30000))
    {
        std::printf("TCP read timeout setup failed: %s\n", error->message.c_str());
        return 1;
    }
    std::byte reply[128];
    auto [received, read_error] = connection->read(reply, sizeof(reply));
    if (read_error)
    {
        std::printf("TCP read failed: %s\n", read_error->message.c_str());
        return 1;
    }
    std::printf("Received %d bytes from the TCP listener\n", received);

    if (auto error = connection->close())
    {
        std::printf("TCP close failed: %s\n", error->message.c_str());
        return 1;
    }
    return 0;
}
```

```sh
cmake -S . -B build -DPICO_BOARD=pico_w
cmake --build build
```

Hold **BOOTSEL** while connecting the Pico W over USB, then copy
`build/pico_toolkit_demo.uf2` to the mounted drive. The greeting should appear
in the TCP listener. The firmware sends it once per boot.
Type a reply in the listener and press Enter within 30 seconds. The Pico
reports the number of bytes it received over USB serial.

### Use MQTT

Add the following to the end of the demo's `CMakeLists.txt`:

```cmake
add_subdirectory(lib/pico_toolkit/pico_mqtt)
target_link_libraries(pico_toolkit_demo PRIVATE pico_mqtt)
```

Include `mqtt_client.hpp` in `main.cpp` and replace everything after the Wi-Fi
connection check with the following code, keeping the final brace of `main()`.
Use the IPv4 address of a broker reachable from the Pico W that accepts plain
MQTT on port `1883`. If it requires credentials, set `options.username` and
`options.password`. Plain TCP carries those credentials without encryption.

```cpp
    MqttClient mqtt(network);
    MqttConnectMessage options;
    options.client_id = "pico-w-demo";
    options.keep_alive = 30;

    if (auto error = mqtt.connect({"tcp", "192.168.1.100", 1883}, options))
    {
        std::printf("MQTT connection failed: %s\n", error->message.c_str());
        return 1;
    }
    if (auto error = mqtt.subscribe("demo/pico/in"))
    {
        std::printf("MQTT subscribe failed: %s\n", error->message.c_str());
        return 1;
    }
    if (auto error = mqtt.publish("demo/pico/out", "online"))
    {
        std::printf("MQTT publish failed: %s\n", error->message.c_str());
        return 1;
    }

    while (true)
    {
        if (auto error = mqtt.poll())
        {
            std::printf("MQTT polling failed: %s\n", error->message.c_str());
            return 1;
        }
        while (mqtt.has_message())
        {
            auto [message, error] = mqtt.next_message();
            if (error)
            {
                std::printf("MQTT receive failed: %s\n", error->message.c_str());
                return 1;
            }
            std::printf("Received %zu bytes on %s\n",
                        message.payload.size(), message.topic_name.c_str());
        }
        sleep_ms(10);
    }
```

Subscribe to `demo/pico/out` from another MQTT client before booting the Pico W
to see the `online` message. Publish to `demo/pico/in` after the Pico has
connected and subscribed to see the received byte count over USB serial.

## API behavior

- **Errors and ownership.** Operations return `std::optional<Error>`, either
  alone or with a result in a tuple. An empty optional means success.
  `dial_*` and `listen_*` return owning `std::unique_ptr` handles. Keep
  `Network` alive until those handles and any `MqttClient` are destroyed.
- **Wi-Fi and addressing.** Call `initialize()`, then choose
  `connect_to_wifi_station()` or `setup_wifi_access_point()`. AP setup starts
  DHCP for `192.168.4.0/24`. Use numeric IPv4 addresses for TCP, UDP, and MQTT
  dials. An optional `DnsServer` serves local A records and can return a fallback
  IPv4 address. Keep the attached DNS object alive through `Network` teardown
  and stop it before tearing down the network.
- **Polling.** Drive network activity from your firmware loop. `read_nonblocking()`
  and `accept_nonblocking()` poll internally. Call `cyw43_arch_poll()` regularly
  when the loop is otherwise idle or only serving DHCP/DNS. For MQTT, call
  `MqttClient::poll()` regularly to receive messages, process subscription
  acknowledgements, and drive keep-alive. The network module links the SDK's
  polling backend and supplies its [`lwipopts.h`](pico_net/include/lwipopts.h).
- **Read and accept.** A nonblocking read with a nonempty buffer returns zero
  bytes and no error when no bytes are available. A nonblocking accept returns
  a null pointer and no error when no connection is pending. A TCP peer close
  is reported as an error after buffered data is read. A blocking read waits
  for data, an error, or its configured read timeout.
- **TCP and UDP.** TCP is a byte stream. Check the byte count from `write()`
  and handle short writes. The current write methods perform an immediate
  attempt. The write-deadline setter stores a value, but the implementations
  do not apply it. UDP reads consume one datagram and discard any part that
  does not fit in the buffer. A UDP listener creates a logical session per
  remote IP and port. Destroy or close accepted UDP sessions before closing
  their listener.
- **MQTT.** The client supports sending, subscribing, and receiving at QoS 0
  over plain TCP. `subscribe()` sends the request and `poll()` handles the
  broker's reply. Drain messages with `has_message()` and `next_message()`.
  The application manages reconnects and resubscription.

## Extend the toolkit

Add application protocols above [`Connection`](pico_net/include/connection.hpp)
and [`Listener`](pico_net/include/listener.hpp). Depend on those interfaces when
you need byte I/O and accept behavior, and use
[`Network`](pico_net/include/network.hpp) where Wi-Fi setup, dialing or listening
belongs. Keep protocol framing and state in the protocol module.

For a new library module, create a directory with `include/`, `src/`, and a
`CMakeLists.txt` that defines its own target. Declare its dependencies on that
target, using `PUBLIC` when its public headers expose a dependency. Link only
the lowest-level Toolkit modules the feature needs. Follow the separation in
`pico_mqtt`, where the
[encoder](pico_mqtt/include/mqtt_encoder.hpp) and
[parser](pico_mqtt/include/mqtt_parser.hpp) handle packets and the
[client](pico_mqtt/include/mqtt_client.hpp) handles connection state and I/O.

## API reference and license

Generate the API reference from the repository root with `doxygen Doxyfile`
and open `docs/html/index.html`. The current Doxygen configuration covers
`pico_core` and `pico_net`. It currently produces warnings for missing
documentation inputs and an unresolved MQTT group. The MQTT API is declared in
[`pico_mqtt/include/`](pico_mqtt/include).

Pico Toolkit is released under the [MIT License](LICENSE).
