#!/bin/bash
# The log (SEGGER RTT) through the debug probe, without stopping the
# program: the frame rate and the time per frame every 5 seconds, plus what
# the application prints. ./monitor.sh [SECONDS] (default 10). Needs OpenOCD
# and nc. Lines typed here go to the application (app::hooks.command), if it
# takes commands: nc sends them to OpenOCD's RTT server, which writes them
# to the board's RTT input.
cd "$(dirname "$0")"
SECONDS_TO_READ=${1:-10}
openocd -f interface/cmsis-dap.cfg -f target/rp2040.cfg -c "adapter speed 5000" \
  -c "init" -c "rtt setup 0x20000000 0x42000 \"SEGGER RTT\"" -c "rtt start" \
  -c "rtt server start 19021 0" >/dev/null 2>&1 &
OCD=$!
sleep 3
timeout --foreground "$SECONDS_TO_READ" nc localhost 19021
kill $OCD 2>/dev/null
wait $OCD 2>/dev/null
