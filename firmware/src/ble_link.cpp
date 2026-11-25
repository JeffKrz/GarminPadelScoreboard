#include "ble_link.hpp"

#include <cstdio>
#include <cstring>

#include "btstack.h"
#include "padel_scoreboard.h"  // Generated from padel_scoreboard.gatt.
#include "pico/cyw43_arch.h"
#include "protocol.hpp"

namespace ble_link {
namespace {

constexpr uint16_t command_handle =
    ATT_CHARACTERISTIC_cef10002_7c11_4556_82d9_c57138290446_01_VALUE_HANDLE;
constexpr uint16_t state_handle =
    ATT_CHARACTERISTIC_cef10003_7c11_4556_82d9_c57138290446_01_VALUE_HANDLE;
constexpr uint16_t state_cccd_handle =
    ATT_CHARACTERISTIC_cef10003_7c11_4556_82d9_c57138290446_01_CLIENT_CONFIGURATION_HANDLE;

// Service UUID in advertising order (little-endian).
constexpr uint8_t service_uuid_le[16] = {0x46, 0x04, 0x29, 0x38, 0x71, 0xc5, 0xd9, 0x82,
                                         0x56, 0x45, 0x11, 0x7c, 0x01, 0x00, 0xf1, 0xce};

// Flags + complete list of 128-bit service UUIDs + shortened name: 31 bytes max.
uint8_t adv_data[] = {
    0x02, BLUETOOTH_DATA_TYPE_FLAGS, 0x06,
    0x11, BLUETOOTH_DATA_TYPE_COMPLETE_LIST_OF_128_BIT_SERVICE_CLASS_UUIDS,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // filled in init()
    0x06, BLUETOOTH_DATA_TYPE_SHORTENED_LOCAL_NAME, 'P', 'a', 'd', 'e', 'l',
};
static_assert(sizeof(adv_data) <= 31, "advertising data too long");

const uint8_t scan_response[] = {
    0x0b, BLUETOOTH_DATA_TYPE_COMPLETE_LOCAL_NAME, 'P', 'a', 'd', 'e', 'l', 'S', 'c', 'o', 'r', 'e',
};

CommandHandler command_handler = nullptr;
btstack_packet_callback_registration_t hci_event_registration;
hci_con_handle_t connection = HCI_CON_HANDLE_INVALID;
bool notifications_enabled = false;
bool notify_pending = false;
uint8_t state_value[protocol::state_size];

void start_advertising() {
  bd_addr_t null_addr = {0};
  // 100 ms interval (units of 0.625 ms), connectable undirected, all channels.
  gap_advertisements_set_params(160, 160, 0, 0, null_addr, 0x07, 0x00);
  gap_advertisements_set_data(sizeof(adv_data), adv_data);
  gap_scan_response_set_data(sizeof(scan_response), const_cast<uint8_t *>(scan_response));
  gap_advertisements_enable(1);
  printf("ble: advertising as PadelScore\n");
}

void request_notify() {
  if (connection != HCI_CON_HANDLE_INVALID && notifications_enabled) {
    notify_pending = true;
    att_server_request_can_send_now_event(connection);
  }
}

void packet_handler(uint8_t packet_type, uint16_t, uint8_t *packet, uint16_t) {
  if (packet_type != HCI_EVENT_PACKET) {
    return;
  }
  switch (hci_event_packet_get_type(packet)) {
    case BTSTACK_EVENT_STATE:
      if (btstack_event_state_get_state(packet) == HCI_STATE_WORKING) {
        bd_addr_t address;
        gap_local_bd_addr(address);
        printf("ble: up, address %s\n", bd_addr_to_str(address));
        start_advertising();
      }
      break;
    case ATT_EVENT_CONNECTED:
      connection = att_event_connected_get_handle(packet);
      printf("ble: connected\n");
      break;
    case ATT_EVENT_DISCONNECTED:
      connection = HCI_CON_HANDLE_INVALID;
      notifications_enabled = false;
      notify_pending = false;
      printf("ble: disconnected\n");
      break;
    case ATT_EVENT_CAN_SEND_NOW:
      if (notify_pending && connection != HCI_CON_HANDLE_INVALID) {
        notify_pending = false;
        att_server_notify(connection, state_handle, state_value, sizeof(state_value));
      }
      break;
    case SM_EVENT_JUST_WORKS_REQUEST:
      sm_just_works_confirm(sm_event_just_works_request_get_handle(packet));
      break;
    default:
      break;
  }
}

uint16_t att_read_callback(hci_con_handle_t, uint16_t att_handle, uint16_t offset, uint8_t *buffer,
                           uint16_t buffer_size) {
  if (att_handle == state_handle) {
    return att_read_callback_handle_blob(state_value, sizeof(state_value), offset, buffer, buffer_size);
  }
  return 0;
}

int att_write_callback(hci_con_handle_t con_handle, uint16_t att_handle, uint16_t, uint16_t offset,
                       uint8_t *buffer, uint16_t buffer_size) {
  if (att_handle == state_cccd_handle) {
    notifications_enabled =
        buffer_size >= 2 && little_endian_read_16(buffer, 0) == GATT_CLIENT_CHARACTERISTICS_CONFIGURATION_NOTIFICATION;
    connection = con_handle;
    printf("ble: notifications %s\n", notifications_enabled ? "on" : "off");
    if (notifications_enabled) {
      request_notify();  // Send the current score right away.
    }
    return 0;
  }
  if (att_handle == command_handle) {
    if (offset != 0 || buffer_size != 1) {
      return ATT_ERROR_INVALID_ATTRIBUTE_VALUE_LENGTH;
    }
    printf("ble: command 0x%02x\n", buffer[0]);
    if (command_handler) {
      command_handler(buffer[0]);
    }
    return 0;
  }
  return 0;
}

}  // namespace

bool init(CommandHandler on_command) {
  command_handler = on_command;

  if (cyw43_arch_init()) {
    printf("ble: cyw43 init failed\n");
    return false;
  }

  // adv_data holds the service UUID at offset 5.
  memcpy(&adv_data[5], service_uuid_le, sizeof(service_uuid_le));

  l2cap_init();
  sm_init();
  // The watch may ask to pair; accept "Just Works" without bonding UI.
  sm_set_io_capabilities(IO_CAPABILITY_NO_INPUT_NO_OUTPUT);
  sm_set_authentication_requirements(SM_AUTHREQ_BONDING);

  att_server_init(profile_data, att_read_callback, att_write_callback);

  hci_event_registration.callback = &packet_handler;
  hci_add_event_handler(&hci_event_registration);
  sm_add_event_handler(&hci_event_registration);
  att_server_register_packet_handler(packet_handler);

  hci_power_control(HCI_POWER_ON);
  return true;
}

void poll() {
  cyw43_arch_poll();
}

void publish_state(const uint8_t *state, size_t size) {
  if (size != sizeof(state_value)) {
    return;
  }
  memcpy(state_value, state, size);
  request_notify();
}

bool connected() {
  return connection != HCI_CON_HANDLE_INVALID;
}

}  // namespace ble_link
