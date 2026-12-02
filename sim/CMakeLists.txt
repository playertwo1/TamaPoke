# Simulador de PC de TamaPoke (SDL2 + el sketch real).
#   cmake -S sim -B sim/build -G Ninja && cmake --build sim/build
# En Windows: MSYS2 UCRT64 (gcc, cmake, ninja, SDL2, pkg-config). En Linux/WSL: g++, SDL2.
cmake_minimum_required(VERSION 3.16)
project(tamapoke_sim CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

get_filename_component(REPO "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
set(GFX_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/GFX_Library_for_Arduino/src")
set(JSON_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ArduinoJson/src")

find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)
find_package(ZLIB REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

# 1) el sketch: las pestañas .ino unidas como hace arduino-cli
set(SKETCH_CPP "${CMAKE_CURRENT_BINARY_DIR}/sketch.cpp")
file(GLOB INO_FILES "${REPO}/*.ino")
file(GLOB GAME_HEADERS "${REPO}/*.h")
add_custom_command(
  OUTPUT "${SKETCH_CPP}"
  COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/gen_sketch.py" "${REPO}" "${SKETCH_CPP}"
  DEPENDS ${INO_FILES} "${CMAKE_CURRENT_SOURCE_DIR}/gen_sketch.py"
  COMMENT "Uniendo las pestañas .ino en sketch.cpp")

# 2) los .cpp del juego (los que no necesitan hardware); el resto lo cubre stubs.cpp
set(GAME_CPP
  chess.cpp farm.cpp friendmsg.cpp holiday.cpp i18n.cpp linkproto.cpp mail.cpp memoir.cpp
  pet.cpp photos.cpp sdmon.cpp stackchan.cpp walltime.cpp weather.cpp)
list(TRANSFORM GAME_CPP PREPEND "${REPO}/")

add_executable(tamapoke_sim
  "${SKETCH_CPP}" ${GAME_CPP}
  main.cpp window.cpp png.cpp platform.cpp stubs.cpp demo.cpp
  "${REPO}/test/shim/shim.cpp"
  "${GFX_DIR}/Arduino_GFX.cpp" "${GFX_DIR}/Arduino_G.cpp" "${GFX_DIR}/Arduino_DataBus.cpp"
  "${GFX_DIR}/canvas/Arduino_Canvas.cpp")

# sim/shim va antes que test/shim: su Arduino.h hace include_next del de los tests
target_include_directories(tamapoke_sim PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/shim" "${REPO}/test/shim" "${CMAKE_CURRENT_SOURCE_DIR}"
  "${GFX_DIR}" "${JSON_DIR}" "${REPO}")
target_include_directories(tamapoke_sim SYSTEM PRIVATE ${SDL2_INCLUDE_DIRS})
target_compile_definitions(tamapoke_sim PRIVATE TAMAPOKE_SIM SIM_SD_DEFAULT="${REPO}/tools/sdcard")
target_compile_options(tamapoke_sim PRIVATE -w -include "${CMAKE_CURRENT_SOURCE_DIR}/shim/sim_compat.h")
target_link_directories(tamapoke_sim PRIVATE ${SDL2_LIBRARY_DIRS})
target_link_libraries(tamapoke_sim PRIVATE ${SDL2_LIBRARIES} ZLIB::ZLIB)
if(WIN32)
  target_link_libraries(tamapoke_sim PRIVATE mingw32)
  target_link_options(tamapoke_sim PRIVATE -static-libgcc -static-libstdc++)
endif()
