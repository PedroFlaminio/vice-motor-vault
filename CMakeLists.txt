cmake_minimum_required(VERSION 3.24)
project(vice_motor_vault LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options($<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

find_package(modsdk 1.7.1 CONFIG REQUIRED)
# The SDK generator writes the header directly and needs this directory to exist.
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/modsdk-bindings/include/modsdk")
file(GLOB retratos_individuais CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/individual-*.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/policia-*.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/especial-*.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/ui-*.png")
modsdk_add_mod(veiculos_vodka SOURCES veiculos.cpp BINDINGS IMGUI
    FILES cards-terrestres.png cards-especiais.png cards-compactos.png cards-cupes-a.png cards-cupes-b.png
          ${retratos_individuais})
target_link_libraries(veiculos_vodka PRIVATE Xinput Windowscodecs Ole32)
