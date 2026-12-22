cmake_minimum_required(VERSION 3.24)
project(vice_motor_vault LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options($<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

find_package(modsdk 1.7.1 CONFIG REQUIRED)
# The SDK generator writes the header directly and needs this directory to exist.
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/modsdk-bindings/include/modsdk")
file(GLOB retratos_individuais CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/individual-*.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/police-*.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/special-*.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui-*.png")
modsdk_add_mod(vice_motor_vault SOURCES vehicles.cpp BINDINGS IMGUI
    FILES assets/cards-land.png assets/cards-special.png assets/cards-compacts.png assets/cards-coupes-a.png assets/cards-coupes-b.png
          ${retratos_individuais})
target_link_libraries(vice_motor_vault PRIVATE Xinput Windowscodecs Ole32)

# The panel shows the version declared in mod.toml.
file(STRINGS mod.toml version_line REGEX "^[ \t]*version[ \t]*=")
string(REGEX REPLACE "^[^\"]*\"([^\"]*)\".*$" "\\1" mod_version "${version_line}")
target_compile_definitions(vice_motor_vault PRIVATE "VICE_MOTOR_VAULT_VERSION=\"${mod_version}\"")
