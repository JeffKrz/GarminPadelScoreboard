#pragma once

#include <cstddef>
#include <cstdint>

#include "match.hpp"

// BLE protocol between the watch (GATT client) and the scoreboard (server).
// The watch-side mirror is watch/source/Protocol.mc: keep both in sync.
//
// Service  cef10001-7c11-4556-82d9-c57138290446
//   Command  cef10002-...  write (with or without response), 1 byte: Command
//   State    cef10003-...  read + notify, state_size bytes:
//     [0]    protocol version (1)
//     [1]    flags: bit0 tiebreak, bit1 finished, bit2 server is B,
//                   bit3 winner is B, bit4 golden point rule
//     [2]    current set index (0..2)
//     [3..5] games of team A per set
//     [6..8] games of team B per set
//     [9]    points of team A   (regular: 0..3 = 0/15/30/40, 4 = AD;
//     [10]   points of team B    tiebreak: points won)
namespace protocol {

constexpr uint8_t version = 1;
constexpr size_t state_size = 11;

enum class Command : uint8_t {
  PointA = 0x01,
  PointB = 0x02,
  Undo = 0x03,
  NewMatch = 0x04,
};

namespace flags {
constexpr uint8_t tiebreak = 1 << 0;
constexpr uint8_t finished = 1 << 1;
constexpr uint8_t server_b = 1 << 2;
constexpr uint8_t winner_b = 1 << 3;
constexpr uint8_t golden_point = 1 << 4;
}  // namespace flags

void encode_state(const padel::State &state, const padel::Rules &rules, uint8_t (&out)[state_size]);

// Applies a command to the match. Returns false for unknown commands.
bool apply(padel::Match &match, uint8_t command);

}  // namespace protocol
