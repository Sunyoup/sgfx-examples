#!/bin/bash
# Regenerates app/model/ from assets/: the character as an atlas
# (rgb_chan.hpp) and as one texture per image (rgb_chan_sep.hpp), and the
# pop star. The results are kept in the repository; this is for after a
# change of a converter or of the art.
set -eu
cd "$(dirname "$0")"
: "${SHAPOGFX_PATH:?set SHAPOGFX_PATH to the ShapoGFX checkout}"
PYTHON=${PYTHON:-python3}
DBONES=("$PYTHON" "$SHAPOGFX_PATH/bin/dbones2cpp" --scale 0.4 --fit-rotate --out-format auto)
"${DBONES[@]}" assets/rgb_chan/rgb_chan_ske.json app/model/rgb_chan.hpp
"${DBONES[@]}" --atlas-width 0 assets/rgb_chan/rgb_chan_ske.json app/model/rgb_chan_sep.hpp
"$PYTHON" "$SHAPOGFX_PATH/bin/svg2cpp" --rig --fps 30 assets/pop_star.svg app/model/pop_star.hpp
