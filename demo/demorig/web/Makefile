# demorig as a web page: `make` writes ../../../docs/demorig/demorig.wasm
# (needs Emscripten), `make check` runs it in Node.js. See web.mk.
WEB_SCREEN := 480x320
WEB_NAME := demorig
WEB_OUT_DIR := ../../../docs/demorig
WEB_CONFIG_DIR := ../host
WEB_FLAGS := -DWEB_MIN_W=64 -DWEB_MIN_H=64 -DWEB_MAX_W=1280 -DWEB_MAX_H=1280 -DWEB_MAX_PIXELS=921600
WEB_PAGE := no
include web.mk
