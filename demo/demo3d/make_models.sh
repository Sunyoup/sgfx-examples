#!/bin/bash
# Regenerates the scenes' models: assets/<scene>/make_assets.py writes the
# .glb (and the constants the scene's code shares with it), gltf2cpp turns
# it into app/model/<scene>.hpp. The results are kept in the repository;
# this is for after a change of a generator. Needs numpy, pygltflib and
# Pillow.
set -eu
cd "$(dirname "$0")"
: "${SHAPOGFX_PATH:?set SHAPOGFX_PATH to the ShapoGFX checkout}"
PYTHON=${PYTHON:-python3}
for scene in plant_by_the_window snowy_mountain nightmare_city arowana_tank; do
  "$PYTHON" assets/$scene/make_assets.py app/model/${scene}_constants.hpp
done
"$PYTHON" assets/arowana/make_assets.py
for scene in plant_by_the_window snowy_mountain nightmare_city arowana arowana_tank; do
  "$PYTHON" "$SHAPOGFX_PATH/bin/gltf2cpp" --vertex-format packed --namespace ${scene}_model \
    assets/$scene/$scene.glb app/model/$scene.hpp
done
"$PYTHON" "$SHAPOGFX_PATH/bin/img2cpp" --name watermark --namespace demo3d_model \
  assets/watermark_dark_100.png app/model/watermark.hpp
