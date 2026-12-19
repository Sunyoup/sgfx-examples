# demo3d as a web page: `make` writes ../../../docs/demo3d/demo3d.wasm
# (needs Emscripten), `make check` runs it in Node.js. See web.mk.
WEB_SCREEN := 480x320
WEB_NAME := demo3d
WEB_OUT_DIR := ../../../docs/demo3d
WEB_CONFIG_DIR := ../host
WEB_FLAGS := -DSHAPOGFX3D_SHADER=1 -DWEB_MIN_W=160 -DWEB_MIN_H=120 -DWEB_MAX_W=960 -DWEB_MAX_H=720 -DWEB_LANDSCAPE_ONLY=1
WEB_PAGE := no
include web.mk
