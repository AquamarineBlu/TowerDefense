cmake_minimum_required(VERSION 4.3)
project(Tower_Defense C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Compatibilidade com dependências que declaram versões antigas do CMake
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

include(FetchContent)

# ---------- raylib ----------
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5
        GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(raylib)

# ---------- Seu programa ----------
add_executable(Tower_Defense main.c)

# Pasta include/ do projeto, onde está o raygui.h
target_include_directories(Tower_Defense PRIVATE ${CMAKE_SOURCE_DIR}/include)

target_link_libraries(Tower_Defense PRIVATE raylib)