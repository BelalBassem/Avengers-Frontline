cmake_minimum_required(VERSION 3.16)
project(Avengers_FrontLine LANGUAGES C CXX)

find_package(glfw3 3.3 REQUIRED)
find_package(OpenGL REQUIRED)

add_executable(Avengers_FrontLine
    src/gui/gui.cpp
    src/game/game.cpp
    src/game/lane.cpp
    src/game/melee.cpp
    src/game/range.cpp
    src/game/defense.cpp
    src/game/enemyUpper.cpp
    src/game/enemyLower.cpp
    src/game/enemyMelee.cpp
    src/game/projectile.cpp
    src/game/collectible.cpp
    src/game/credits.cpp
    include/glad.c
    include/miniaudio.c
)
target_compile_features(Avengers_FrontLine PRIVATE cxx_std_17)
target_include_directories(Avengers_FrontLine PRIVATE include)
target_link_libraries(Avengers_FrontLine PRIVATE glfw OpenGL::GL)
