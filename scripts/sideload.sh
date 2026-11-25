#!/bin/bash
# Wait for the watch in MTP mode, then copy the .prg into GARMIN/Apps.
PRG="${1:-$(dirname "$0")/../watch/bin/PadelScore.prg}"
for i in $(seq 1 300); do
  ROOT=$(gio mount -li 2>/dev/null | grep -o 'mtp://091e_[0-9a-f]*_[0-9a-f]*/' | head -1)
  if [ -n "$ROOT" ]; then
    echo "$(date +%T) found $ROOT"
    gio mount "$ROOT" 2>&1
    for s in 1 2 3 4 5; do
      STORE=$(gio list "$ROOT" 2>/dev/null | head -1)
      [ -n "$STORE" ] && break; sleep 1
    done
    echo "storage: $STORE"
    APPS=$(gio list "$ROOT$STORE/GARMIN/" 2>/dev/null | grep -ix apps)
    echo "apps dir: $APPS"
    [ -z "$APPS" ] && { echo "no GARMIN/Apps dir"; gio list "$ROOT$STORE/GARMIN/"; exit 1; }
    gio copy -p "$PRG" "$ROOT$STORE/GARMIN/$APPS/" && echo COPIED && gio list -l "$ROOT$STORE/GARMIN/$APPS/" | grep -i padel
    exit $?
  fi
  sleep 2
done
echo "timed out waiting for MTP"; exit 1
