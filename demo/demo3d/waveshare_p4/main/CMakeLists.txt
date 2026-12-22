# The application (../../app/, every .cpp file there) with the main.cpp of
# starter/waveshare_p4, which connects it to the board component of that starter.
# config.hpp is the one of this project (..), not the starter's.
set(STARTER "${CMAKE_CURRENT_LIST_DIR}/../../../../starter/waveshare_p4")
file(GLOB APP_SRCS "${CMAKE_CURRENT_LIST_DIR}/../../app/*.cpp")

idf_component_register(
    SRCS "${STARTER}/main/main.cpp" ${APP_SRCS}
    INCLUDE_DIRS ".." "../../app"
    PRIV_REQUIRES board shapo-gfx
)
