# The application (../../app/, every .cpp file there) with the main.cpp of
# starter/m5cores3, which connects it to the board component of that starter.
# config.hpp is the one of this project (..), not the starter's.
set(STARTER "${CMAKE_CURRENT_LIST_DIR}/../../../../starter/m5cores3")
file(GLOB APP_SRCS "${CMAKE_CURRENT_LIST_DIR}/../../app/*.cpp")

idf_component_register(
    SRCS "${STARTER}/main/main.cpp" ${APP_SRCS}
    INCLUDE_DIRS ".." "../../app"
    PRIV_REQUIRES board shapo-gfx
)

# One texture per image rather than the atlas: the parts are read from flash
# through the cache, and without the atlas rows' padding a frame touches a
# third fewer cache lines (rgb_chan: 216 KB instead of 321 KB per frame).
target_compile_definitions(${COMPONENT_LIB} PRIVATE
    DEMORIG_MODEL_HEADER="model/rgb_chan_sep.hpp")
