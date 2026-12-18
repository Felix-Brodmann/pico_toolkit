# Testing Pico Toolkit

## Host unit tests

From the repository root, use a C++20 compiler and CMake 3.16 or later.

```sh
cmake -S tests -B build/host-tests
cmake --build build/host-tests
ctest --test-dir build/host-tests --output-on-failure
```

CMake uses an installed doctest package when available and fetches doctest
v2.4.12 otherwise. The MQTT tests run on the host without the Pico SDK,
Wi-Fi, or a broker. They check wire bytes, invalid inputs, a PUBLISH round
trip across the Remaining Length boundary, and delivery when CONNACK and
PUBLISH arrive together on a simulated connection.

## Pico W hardware and MQTT integration tests

Set `PICO_SDK_PATH` to an initialized Pico SDK with its submodules. Copy
`tests/hardware/mqtt_test_config.example.hpp` to a private location outside the
repository and enter your Wi-Fi settings, a unique MQTT client ID, and the
IPv4 address of a local MQTT broker. The broker must accept plain MQTT 3.1.1 on
port 1883 and allow the client to publish and subscribe to its test topic.

```sh
cmake -S tests/hardware -B build/pico-tests -DPICO_BOARD=pico_w \
  -DPICO_TOOLKIT_TEST_CONFIG=/absolute/path/to/mqtt_test_config.hpp
cmake --build build/pico-tests
```

- **MQTT broker integration.** Flash `mqtt_broker_test.uf2` and open USB serial
  after the device reboots. The Pico connects, subscribes, publishes to its own
  test topic, and prints `PASS: MQTT broker round trip` after receiving the
  expected payload and disconnecting. A failure prints `FAIL:` and the stage.
- **Wi-Fi and TCP smoke test.** Set the credentials and TCP endpoint in
  `pico_net/examples/simple_tcp_connection.cpp` locally and rebuild. Run
  `nc -l 12345` on the computer at that endpoint and flash `tcp_smoke.uf2`.
  When the greeting arrives, type a reply. The Pico prints the reply on USB
  serial.

GitHub Actions runs the host tests and cross-compiles both Pico W targets on
pushes and pull requests. The two runtime checks use a physical Pico W and
run locally.
