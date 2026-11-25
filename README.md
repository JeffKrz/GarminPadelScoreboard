# Garmin Padel Scoreboard

A padel scoreboard on a 64x32 Hub75 LED panel, driven by a Pimoroni
Interstate 75W (RP2350 / Pico 2 W) and controlled from a Garmin fēnix 8 over
Bluetooth LE.

| Folder | What |
| --- | --- |
| `watch/` | Connect IQ watch app (Monkey C) |
| `firmware/` | Panel firmware (C++, Pico SDK + Pimoroni libraries) |
| `scripts/` | Watch build, simulator and sideload helpers |

## Firmware

Prerequisites (Fedora): `sudo dnf install ccache cmake make gcc gcc-c++ git
arm-none-eabi-gcc-cs arm-none-eabi-gcc-cs-c++ arm-none-eabi-binutils-cs
arm-none-eabi-newlib picotool` (or run `ci_install_build_deps` below).

```
mkdir -p firmware/build && cd firmware/build
source ../ci/cpp.sh
ci_prepare_all        # clones Pico SDK 2.1.1 + pimoroni-pico into build/
ci_cmake_configure
ci_cmake_build
picotool load -f -x padel-scoreboard.uf2
```

The first flash needs BOOTSEL (hold it while plugging in USB); after that the
firmware's USB serial lets `picotool -f` reboot the board itself. In VS Code,
**Terminal → Run Build Task → Firmware: build and flash Interstate 75W** does
the same.

On the board:

- **Button A / B** score a point for team A / B (same as the watch).
- **Hold A while powering up** to run the panel test patterns.
- The divider turns blue while the watch is connected.
- The serving player (1/2, yellow) sits at the outer edge of the serving
  team's half: top = serve from the right, bottom = from the left, both =
  golden point, receivers choose.
- A short animation plays after each game, a longer one after each set.
- Logs: `cat /dev/serial/by-id/usb-Raspberry_Pi_Pico_*` (BLE events, commands).

Host checks (no hardware needed): `firmware/tests/run.sh` runs the scoring and
protocol unit tests; `firmware/tools/preview.sh` renders the layout to PNGs.

| File | Purpose |
| --- | --- |
| `src/main.cpp` | Start-up, main loop, buttons |
| `src/match.*` | Padel scoring rules and undo history |
| `src/protocol.*` | BLE command/state encoding |
| `src/ble_link.*` | BTstack GATT server, advertising |
| `src/padel_scoreboard.gatt` | GATT database (compiled to a header) |
| `src/panel.*` | Hub75 panel, frame buffer and text helpers |
| `src/scoreboard_view.*` | Score layout (one 16px row per team) |
| `src/score.hpp` | What the panel displays |
| `src/demo_states.hpp` | Sample scores for the layout preview |
| `src/animations.*` | Game and set celebrations |
| `src/diagnostics.*` | Panel test patterns |

The Hub75 driver must start before the CYW43 radio: it claims PIO0 state
machines 0 and 1 and the radio takes what is left.

## Bluetooth link

The scoreboard is a BLE peripheral advertising as `PadelScore`; the watch
connects as the central. The Pico holds the score; the watch sends commands
and displays the state it gets back.

| | UUID | |
| --- | --- | --- |
| Service | `cef10001-7c11-4556-82d9-c57138290446` | |
| Command | `cef10002-…` | write, 1 byte: `01` point A, `02` point B, `03` undo, `04` new match, `05` other player serves, `06` other team serves |
| State | `cef10003-…` | read + notify, 13 bytes (layout in `firmware/src/protocol.hpp`) |

Serving rules: each game is served by one player, starting from the right and
switching sides every point (also through deuce). Teams alternate games and
each team alternates its two players (A1, B1, A2, B2). In the tiebreak the
first server serves one point, then each following server two (left, then
right). With golden point the receivers choose the side at 40-40. Teams may
change their serving order each set: use the watch menu to correct it.

`tools/ble-client/padel_client.py` (needs `pip install bleak`) stands in for
the watch from a PC: `padel_client.py a a b undo` sends commands and prints
each score update.

## Watch app

Controls: **UP** point A, **DOWN** point B, **START** undo, **tap** left/right
half for a point, **BACK** exit. **Hold UP** opens the match menu: other
player / other team serves, new match, start / save / discard activity.

The first point starts recording a padel activity (sport racket / padel). The
score goes into the FIT file: points and games charts, one lap per set, final
score, sets and winner in the summary. Finishing the match asks to save;
leaving the app saves. Garmin Connect only shows these fields for apps
installed from the Connect IQ store, so publish it as a private beta
(`watch/store/listing.md`); the data is in the FIT file either way.

Needs the Connect IQ SDK (via the SDK Manager) and a developer key at
`~/.garmin/developer_key.der`. On Fedora the SDK Manager and simulator need
webkit2gtk-4.0, so they run in an Ubuntu 22.04 toolbox named `ciq`:

```
toolbox create --distro ubuntu --release 22.04 ciq
toolbox run -c ciq sudo apt-get install -y libwebkit2gtk-4.0-37 libjpeg8 libusb-1.0-0 libsecret-1-0
```

- `scripts/build-watch.sh` — build for the fēnix 8 47mm (`--package` for the store .iq)
- `scripts/simulator.sh` — start the simulator (then run from VS Code or `monkeydo`)
- `scripts/sideload.sh` — copy to the watch over MTP; unplug to install

### Bluetooth in the simulator (nRF52840 DK)

The simulator uses a Nordic board as its BLE radio. An nRF52840 DK (PCA10056)
works with Garmin's **dongle** firmware
(`connectivity_1.0.0_usb_with_s140_6.1.1.hex`, from the Connect IQ BLE guide):

1. Connect both USB ports of the DK (debugger and nRF USB).
2. Flash through the debugger port (drag-and-drop to the JLINK drive is not
   supported on this probe), e.g. with [probe-rs](https://probe.rs):
   `probe-rs download --chip nRF52840_xxAA --binary-format hex --chip-erase --verify <hex>`
   then `probe-rs reset --chip nRF52840_xxAA`.
3. The nRF USB port appears as "nRF52 Connectivity" (`1915:c00a`). The toolbox
   container drops the `dialout` group, so install the uaccess rule:
   `sudo cp tools/udev/70-nrf-connectivity.rules /etc/udev/rules.d/ && sudo udevadm control --reload && sudo udevadm trigger`
4. Simulator → Settings → BLE Settings:
   `/dev/serial/by-id/usb-Nordic_Semiconductor_nRF52_Connectivity_<serial>-if01`

`tools/ble-scan-test/` is a minimal scanner that logs what Connect IQ reports
for each advertiser (name, service UUIDs, manufacturer data, raw size); run it
in the simulator to check the radio, or on the watch to check the fenix 8
scan behaviour.
