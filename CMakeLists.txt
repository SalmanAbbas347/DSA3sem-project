# ============================================================================
#  CMakeLists.txt -- build recipe for the project
#
#  CMake reads this file to generate the actual build files (Makefiles /
#  Visual Studio project). It says: this is a C++17 Qt 6 Widgets+Network
#  application called WasteRoute, built from src/main.cpp (which includes
#  gui/Gui.h and backend/Backend.h). Qt's AUTOMOC runs the meta-object compiler needed
#  for signals/slots, and on Windows the Qt DLLs are copied next to the
#  .exe after building so the program runs by double-clicking it.
#
#  Build by hand:   cmake -S . -B build -G "MinGW Makefiles"
#                   cmake --build build
#                   .\build\WasteRoute.exe
#  ...or simply double-click run.bat, which does all of that for you.
# ============================================================================
cmake_minimum_required(VERSION 3.16)
project(WasteRoute LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# Windows: auto-detect the newest Qt 6 that matches your compiler kit (MinGW or MSVC) under C:/Qt
if(WIN32 AND NOT DEFINED CMAKE_PREFIX_PATH)
  if(MSVC)
    file(GLOB _qt "C:/Qt/6.*/msvc*_64")
  else()
    file(GLOB _qt "C:/Qt/6.*/mingw_64")
  endif()
  list(SORT _qt)
  list(REVERSE _qt)
  if(_qt)
    list(GET _qt 0 _q)
    set(CMAKE_PREFIX_PATH "${_q}")
    message(STATUS "Using Qt from ${_q}")
  endif()
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

add_executable(WasteRoute src/main.cpp src/gui/Gui.h src/backend/Backend.h)
target_link_libraries(WasteRoute PRIVATE Qt6::Widgets Qt6::Network)
if(MSVC)
  target_compile_options(WasteRoute PRIVATE /utf-8)
endif()

# Windows: copy Qt DLLs next to the exe so it runs straight from VS Code
if(WIN32)
  find_program(WINDEPLOY windeployqt HINTS "${Qt6_DIR}/../../../bin")
  if(WINDEPLOY)
    add_custom_command(TARGET WasteRoute POST_BUILD
      COMMAND "${WINDEPLOY}" --no-translations "$<TARGET_FILE:WasteRoute>")
  endif()
endif()
