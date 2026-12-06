#pragma once

#include <cstddef>
#include <cstdint>

// BLE GATT server for the watch (BTstack on the CYW43439). Runs in cyw43
// poll mode: everything happens inside poll(), on the main loop's thread,
// so callbacks may touch the match and the panel directly.
namespace ble_link {

using CommandHandler = void (*)(uint8_t command);

// Call after panel::init() (Hub75 must claim its PIO state machines first).
// Returns false if the radio could not be started.
bool init(CommandHandler on_command);

// Runs the Bluetooth stack; call often from the main loop.
void poll();

// Sets the state characteristic value and notifies the watch if it has
// subscribed. `size` must be protocol::state_size.
void publish_state(const uint8_t *state, size_t size);

bool connected();

}  // namespace ble_link
