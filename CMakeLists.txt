cmake_minimum_required(VERSION 3.14)
project(TowerDefense C)

set(CMAKE_C_STANDARD 11)

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5
        GIT_SHALLOW 1
)
FetchContent_MakeAvailable(raylib)

add_executable(TowerDefense main.c)
target_link_libraries(TowerDefense PRIVATE raylib)