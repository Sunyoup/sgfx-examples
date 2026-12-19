#!/bin/bash
# Copy the files of common/ into every starter (see common/README.md), or
# with --check only tell which copies differ (exit status 1 if any).
#
#   ./sync.sh [--check] [STARTER ...]    # all starters when none is named
set -eu
cd "$(dirname "$0")"
check=
if [ "${1:-}" = --check ]; then check=1; shift; fi
if [ $# -gt 0 ]; then dirs=("$@"); else dirs=(*/); fi
FILES=(app/app.hpp app/app.cpp host/main.cpp preview.sh)
status=0
for dir in "${dirs[@]}"; do
  dir="${dir%/}"
  [ "$dir" = common ] && continue
  for f in "${FILES[@]}"; do
    if ! cmp -s "common/$f" "$dir/$f"; then
      if [ -n "$check" ]; then
        echo "differs: $dir/$f"
        status=1
      else
        mkdir -p "$(dirname "$dir/$f")"
        cp -p "common/$f" "$dir/$f"
        echo "updated: $dir/$f"
      fi
    fi
  done
done
exit $status
