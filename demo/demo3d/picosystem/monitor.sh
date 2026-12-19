#!/bin/bash
# The log (SEGGER RTT through the debug probe; the starter's monitor.sh):
# the frame rate and the time per frame every 5 seconds, plus the demo's
# statistics. ./monitor.sh [SECONDS] (default 10). What is typed here goes
# to the demo as command lines (see ../app/app.cpp), e.g. "show 2".
exec "$(dirname "$0")/../../../starter/picosystem/monitor.sh" "$@"
