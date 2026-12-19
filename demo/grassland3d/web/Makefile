# grassland3d as a web page: `make` writes ../../../docs/grassland3d/grassland3d.wasm
# (needs Emscripten), `make check` runs it in Node.js. See web.mk.
WEB_SCREEN := 480x320
WEB_NAME := grassland3d
WEB_OUT_DIR := ../../../docs/grassland3d
WEB_CONFIG_DIR := ../host
WEB_FLAGS := -DSHAPOGFX3D_SHADER=1 -DWEB_MIN_W=160 -DWEB_MIN_H=120 -DWEB_MAX_W=640 -DWEB_MAX_H=640
WEB_PAGE := no
include web.mk
