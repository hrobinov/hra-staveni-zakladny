cmake_minimum_required(VERSION 3.25)
project(hra_staveni_zakladny LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Knihovny Visual C++ přímo v exe, ať hra jde spustit i na počítači bez
# nainstalovaného Visual C++ Redistributable (platí i pro raylib).
set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# ---------- raylib (stáhne se automaticky při prvním sestavení) ----------
include(FetchContent)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(raylib
  URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
  URL_HASH SHA256=aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(raylib)

# ---------- Hra ----------
add_executable(hra-staveni-zakladny
  src/main.cpp
  src/base_area.cpp
  src/game.cpp
  src/game_draw.cpp
  src/gui.cpp
  src/hero_shop.cpp
  src/base_screen.cpp
  src/buildings_shop.cpp
  src/upgrades_screen.cpp
  src/save.cpp
  src/start_screens.cpp
  src/waves_screen.cpp
  src/zombies_screen.cpp
)
target_link_libraries(hra-staveni-zakladny PRIVATE raylib)

if(MSVC)
  target_compile_options(hra-staveni-zakladny PRIVATE /utf-8 /W4 /permissive-)
  # V Release bez konzolového okna.
  target_link_options(hra-staveni-zakladny PRIVATE
    $<$<CONFIG:Release>:/SUBSYSTEM:WINDOWS>
    $<$<CONFIG:Release>:/ENTRY:mainCRTStartup>
  )
  set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT hra-staveni-zakladny)
endif()
