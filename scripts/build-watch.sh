#!/bin/bash
# Build the watch app.
#   scripts/build-watch.sh [device]   .prg for one device (default fenix847mm), for sideloading
#   scripts/build-watch.sh --package  release .iq for every product in the manifest (store upload)
set -e
SDK=$(cat ~/.Garmin/ConnectIQ/current-sdk.cfg)
KEY=~/.garmin/developer_key.der
cd "$(dirname "$0")/../watch"
mkdir -p bin
if [ "$1" = "--package" ]; then
  "$SDK/bin/monkeyc" -e -r -f monkey.jungle -y "$KEY" -o bin/PadelScore.iq -l 3 -w
else
  "$SDK/bin/monkeyc" -f monkey.jungle -d "${1:-fenix847mm}" -y "$KEY" -o bin/PadelScore.prg -l 3 -w
fi
