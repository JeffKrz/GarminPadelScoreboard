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

- **Button A / B** step through sample scores (until the watch link exists).
- **Hold A while powering up** to run the panel test patterns.
- Logs: `cat /dev/ttyACM0` (or any serial terminal).

| File | Purpose |
| --- | --- |
| `src/main.cpp` | Start-up, buttons, demo states |
| `src/panel.*` | Hub75 panel, frame buffer and text helpers |
| `src/scoreboard_view.*` | Score layout (one 16px row per team) |
| `src/score.hpp` | What the panel displays |
| `src/diagnostics.*` | Panel test patterns |

The Hub75 driver must start before the CYW43 radio: it claims PIO0 state
machines 0 and 1 and the radio takes what is left.

## Watch app

Needs the Connect IQ SDK (via the SDK Manager) and a developer key at
`~/.garmin/developer_key.der`. On Fedora the SDK Manager and simulator need
webkit2gtk-4.0, so they run in an Ubuntu 22.04 toolbox named `ciq`:

```
toolbox create --distro ubuntu --release 22.04 ciq
toolbox run -c ciq sudo apt-get install -y libwebkit2gtk-4.0-37 libjpeg8 libusb-1.0-0 libsecret-1-0
```

- `scripts/build-watch.sh` — build for the fēnix 8 47mm
- `scripts/simulator.sh` — start the simulator (then run from VS Code or `monkeydo`)
- `scripts/sideload.sh` — copy to the watch over MTP; unplug to install
