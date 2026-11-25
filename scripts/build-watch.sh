#!/bin/bash
# Build the watch app for the fenix 8 47mm. Usage: scripts/build-watch.sh [device]
set -e
DEVICE=${1:-fenix847mm}
SDK=$(cat ~/.Garmin/ConnectIQ/current-sdk.cfg)
cd "$(dirname "$0")/../watch"
mkdir -p bin
"$SDK/bin/monkeyc" -f monkey.jungle -d "$DEVICE" -y ~/.garmin/developer_key.der -o bin/PadelScore.prg -w
