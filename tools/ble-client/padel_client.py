#!/usr/bin/env python3
"""Test client for the scoreboard's BLE service (stands in for the watch).

    pip install bleak
    tools/ble-client/padel_client.py                 # connect and watch the score
    tools/ble-client/padel_client.py a a b undo      # send commands, print each update

Commands: a / b (point), undo, new, player (other player serves),
team (other team serves); "a*4" repeats a command.
"""
import asyncio
import sys

from bleak import BleakClient, BleakScanner

SERVICE_UUID = "cef10001-7c11-4556-82d9-c57138290446"
COMMAND_UUID = "cef10002-7c11-4556-82d9-c57138290446"
STATE_UUID = "cef10003-7c11-4556-82d9-c57138290446"

COMMANDS = {"a": 0x01, "b": 0x02, "undo": 0x03, "new": 0x04, "player": 0x05, "team": 0x06}
REGULAR = ["0", "15", "30", "40", "AD"]


def describe(data: bytes) -> str:
    if len(data) < 13 or data[0] != 2:
        return f"unexpected state packet {data.hex()}"
    flags, current_set = data[1], data[2]
    tiebreak = bool(flags & 0x01)
    finished = bool(flags & 0x02)

    def points(value: int) -> str:
        if tiebreak:
            return str(value)
        return REGULAR[value] if value < len(REGULAR) else "?"

    games_a = " ".join(str(g) for g in data[3:3 + current_set + 1])
    games_b = " ".join(str(g) for g in data[6:6 + current_set + 1])
    text = f"A {points(data[9]):>2} [{games_a}]  B {points(data[10]):>2} [{games_b}]"
    serve = data[11]
    side = "either" if serve & 0x04 else ("left" if serve & 0x02 else "right")
    text += f"  serve {'B' if flags & 0x04 else 'A'}{2 if serve & 0x01 else 1} {side}"
    text += f"  sets {data[12] >> 4}-{data[12] & 0x0f}"
    if tiebreak:
        text += "  tiebreak"
    if finished:
        text += f"  FINISHED, winner {'B' if flags & 0x08 else 'A'}"
    return text


async def main(commands: list[str]) -> int:
    print("scanning for the scoreboard...")
    device = await BleakScanner.find_device_by_filter(
        lambda d, adv: SERVICE_UUID in [u.lower() for u in adv.service_uuids], timeout=15)
    if device is None:
        print("not found")
        return 1
    print(f"found {device.name} {device.address}")

    async with BleakClient(device) as client:
        print("connected")
        await client.start_notify(STATE_UUID, lambda _, data: print("notify:", describe(bytes(data))))
        print("read:  ", describe(bytes(await client.read_gatt_char(STATE_UUID))))
        for command in commands:
            print(f"send {command}")
            await client.write_gatt_char(COMMAND_UUID, bytes([COMMANDS[command]]), response=True)
            await asyncio.sleep(0.3)
        if not commands:
            print("watching; Ctrl-C to stop")
            while True:
                await asyncio.sleep(1)
        await asyncio.sleep(0.5)
    return 0


def expand(args: list[str]) -> list[str]:
    commands = []
    for arg in args:
        name, _, count = arg.partition("*")
        commands += [name] * (int(count) if count else 1)
    return commands


if __name__ == "__main__":
    commands = expand(sys.argv[1:])
    unknown = [c for c in commands if c not in COMMANDS]
    if unknown:
        sys.exit(f"unknown command(s): {' '.join(unknown)}; use {', '.join(COMMANDS)}")
    sys.exit(asyncio.run(main(commands)))
