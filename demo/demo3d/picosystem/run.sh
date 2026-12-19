#!/bin/bash
# Build, then write build/demo3d.elf through a CMSIS-DAP probe (Debugprobe)
# on the SWD pins with OpenOCD, and reset. Without a probe: hold X while
# switching the PicoSystem on and copy build/demo3d.uf2 to the drive that
# appears (the log is then out of reach: it goes to RTT, through the probe).
set -eu
cd "$(dirname "$0")"
./build.sh
openocd -f interface/cmsis-dap.cfg -f target/rp2040.cfg -c "adapter speed 5000" \
  -c "program build/demo3d.elf verify reset exit"
