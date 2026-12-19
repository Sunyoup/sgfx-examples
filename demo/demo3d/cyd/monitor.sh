#!/bin/bash
# Serial log: the frame rate and the time per frame (the board every 5 seconds,
# the demo every 2), and the console of the commands (see ../app/app.cpp).
set -eux
IDF_PATH="${IDF_PATH:-${HOME}/esp/esp-idf}"
cd "$(dirname "$0")"
source "${IDF_PATH}/export.sh"
if [ $# -ge 1 ]; then idf.py -p "$1" monitor; else idf.py monitor; fi
