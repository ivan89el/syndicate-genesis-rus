cmake_minimum_required(VERSION 3.20)
project(syndicate C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

find_package(SDL3 REQUIRED CONFIG)

file(GLOB GAME_SOURCES CONFIGURE_DEPENDS src/game/*.c src/game/*.S)
add_executable(syndicate src/host/main.cpp src/host/gfx.cpp src/host/assets.cpp src/host/graphics.cpp src/host/music.cpp
                         src/host/audio.cpp src/ymfm/ymfm_opn.cpp src/ymfm/ymfm_adpcm.cpp src/ymfm/ymfm_ssg.cpp
                         ${GAME_SOURCES})
# The game code relies on 2's complement wrap-around and type punning like the original.
set_source_files_properties(${GAME_SOURCES} PROPERTIES COMPILE_OPTIONS "-fwrapv;-fno-strict-aliasing;-Wno-error=incompatible-pointer-types;-Wno-error=int-conversion;-Wno-return-mismatch;-Wno-incompatible-pointer-types;-Wno-return-type")
target_compile_options(syndicate PRIVATE -Wall -Wtype-limits -Wno-parentheses -Wno-unused-variable -Wno-unused-but-set-variable)
target_link_libraries(syndicate PRIVATE SDL3::SDL3)
if(WIN32)
  set_target_properties(syndicate PROPERTIES WIN32_EXECUTABLE TRUE)
  target_link_options(syndicate PRIVATE -static -s)
endif()
set_target_properties(syndicate PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
