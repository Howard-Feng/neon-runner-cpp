cmake_minimum_required(VERSION 3.16)
project(neon_runner_cpp VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- 获取 raylib 5.0 ----
# 优先使用系统已安装的 raylib；否则用 FetchContent 从 GitHub 拉取源码自动构建
find_package(raylib 5.0 QUIET)

if(NOT raylib_FOUND)
    include(FetchContent)
    set(FETCHCONTENT_QUIET OFF)
    FetchContent_Declare(raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG        5.0
        GIT_SHALLOW    TRUE
    )
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(raylib)
endif()

# ---- 游戏源文件 ----
set(SOURCES
    src/main.cpp
    src/game.cpp
    src/scene.cpp
    src/player.cpp
    src/entities.cpp
    src/audio.cpp
)

add_executable(neon_runner ${SOURCES})
target_include_directories(neon_runner PRIVATE src)
target_link_libraries(neon_runner PRIVATE raylib)

# Windows 下链接图形/音频系统库
if(WIN32)
    target_link_libraries(neon_runner PRIVATE opengl32 gdi32 winmm)
endif()

#  MSVC 下使用 UTF-8 源码编码
if(MSVC)
    target_compile_options(neon_runner PRIVATE /utf-8)
endif()
