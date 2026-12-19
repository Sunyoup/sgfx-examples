# shader3d as a web page: `make` writes ../../../docs/shader3d/shader3d.wasm
# (needs Emscripten), `make check` runs it in Node.js. See web.mk.
WEB_SCREEN := 360x480
WEB_NAME := shader3d
WEB_OUT_DIR := ../../../docs/shader3d
WEB_CONFIG_DIR := ../host
WEB_FLAGS := -DSHAPOGFX3D_SHADER=1 -DWEB_MIN_W=180 -DWEB_MIN_H=240 -DWEB_MAX_W=720 -DWEB_MAX_H=960 -DWEB_UPRIGHT_ONLY=1
WEB_PAGE := no
include web.mk
