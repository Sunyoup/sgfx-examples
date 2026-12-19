# Files shared by the starters

The master copies of what is identical in every starter: the application
interface and the sample application (`app/app.hpp`, `app/app.cpp`), the PC
preview (`host/main.cpp`) and `preview.sh`. A starter is self-contained and
does not refer to this directory: `../sync.sh` copies these files into each
starter, and `../sync.sh --check` tells whether any copy differs.

Change these files here, then run `../sync.sh`.
