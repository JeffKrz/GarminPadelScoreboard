#!/bin/bash
# Start the Connect IQ simulator inside the Ubuntu 22.04 toolbox (Fedora lacks webkit2gtk-4.0).
SDK=$(cat ~/.Garmin/ConnectIQ/current-sdk.cfg)
exec toolbox run -c ciq "$SDK/bin/simulator"
