cmake_minimum_required(VERSION 3.16)

# Enable both C (.c files) and C++ (.cpp files).
project(Template LANGUAGES C CXX)

find_package(glfw3 3.3 REQUIRED)
find_package(OpenGL REQUIRED)

# List every implementation file belonging to the executable.
add_executable(Template
    src/main.cpp
    include/glad.c

    # Add future files here, for example:
    # src/game/Player.cpp
    # src/game/Enemy.cpp
    # src/helpers.c
)

target_compile_features(Template PRIVATE cxx_std_17)

# Where the compiler looks for your headers.
target_include_directories(Template PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(Template PRIVATE
    glfw
    OpenGL::GL
)